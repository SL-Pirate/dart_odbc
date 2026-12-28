import 'package:dart_odbc/dart_odbc.dart';
import 'package:dart_odbc/src/odbc_non_blocking/worker.dart';
import 'package:dart_odbc/src/worker/client.dart';
import 'package:dart_odbc/src/worker/message.dart';
import 'package:logging/logging.dart';

/// Non-blocking ODBC client implementation.
class DartOdbc implements IDartOdbc {
  /// Constructor for [DartOdbc].
  DartOdbc({this.dsn, this.pathToDriver});

  /// Data Source Name.
  final String? dsn;

  /// Path to the ODBC driver.
  final String? pathToDriver;

  final Logger _log = Logger('DartOdbcNonBlocking');

  IsolateClient? _isolateClient;
  bool _inTransaction = false;
  int _pendingBegins = 0;

  @override
  Future<void> connect({
    required String username,
    required String password,
  }) async {
    await _closeForReconnect();

    _isolateClient = OdbcIsolateClient(
      dsn: dsn,
      pathToDriver: pathToDriver,
    );

    final result = await _isolateClient!.request(
      RequestPayload(
        OdbcCommand.connect.name,
        {
          'username': username,
          'password': password,
        },
      ),
    );

    if (result is ErrorPayload) {
      _logStackTrace(result.stackTrace);
      throw ODBCException('Error connecting: ${result.data}');
    }
  }

  @override
  Future<String> connectWithConnectionString(String connectionString) async {
    await _closeForReconnect();

    _isolateClient = OdbcIsolateClient(
      dsn: dsn,
      pathToDriver: pathToDriver,
    );

    final response = await _isolateClient!.request(
      RequestPayload(
        OdbcCommand.connectWithConnectionString.name,
        {'connectionString': connectionString},
      ),
    );

    if (response is ErrorPayload) {
      _logStackTrace(response.stackTrace);
      throw ODBCException(
        'Error connecting with connection string: ${response.data}',
      );
    }

    return (response as ResponsePayload).data as String;
  }

  @override
  Future<void> disconnect() async {
    if (_isolateClient == null) return;

    final response = await _isolateClient!.request(
      RequestPayload(
        OdbcCommand.disconnect.name,
      ),
    );

    if (response is ErrorPayload) {
      _logStackTrace(response.stackTrace);
      throw ODBCException('Error disconnecting: ${response.data}');
    }

    await _isolateClient!.close();
    _isolateClient = null;
    _inTransaction = false;
  }

  Future<void> _closeForReconnect() async {
    if (_inTransaction || _pendingBegins > 0) {
      throw ODBCException(
        'A transaction is active, commit, roll back or disconnect first',
      );
    }

    await _isolateClient?.close();
  }

  @override
  Future<void> beginTransaction() async {
    _pendingBegins++;
    try {
      await _requestTransaction(
        OdbcCommand.beginTransaction,
        'Error beginning transaction',
      );
    } finally {
      _pendingBegins--;
    }
  }

  @override
  Future<void> commit() {
    return _requestTransaction(
      OdbcCommand.commit,
      'Error committing transaction',
    );
  }

  @override
  Future<void> rollback() {
    return _requestTransaction(
      OdbcCommand.rollback,
      'Error rolling back transaction',
    );
  }

  Future<void> _requestTransaction(
    OdbcCommand command,
    String errorMessage,
  ) async {
    if (_isolateClient == null) {
      throw ODBCException('Not connected to any database.');
    }

    final response = await _isolateClient!.request(
      RequestPayload(command.name),
    );

    if (response is ErrorPayload) {
      _logStackTrace(response.stackTrace);
      throw ODBCException('$errorMessage: ${response.data}');
    }

    _inTransaction = command == OdbcCommand.beginTransaction;
  }

  @override
  Future<List<Map<String, dynamic>>> execute(
    String query, {
    List<dynamic>? params,
  }) async {
    if (_isolateClient == null) {
      throw ODBCException('Not connected to any database.');
    }

    final response = await _isolateClient!.request(
      RequestPayload(
        OdbcCommand.execute.name,
        {
          'query': query,
          'params': params,
        },
      ),
    );

    if (response is ErrorPayload) {
      _logStackTrace(response.stackTrace);
      throw ODBCException('Error executing query: ${response.data}');
    }

    return _getQueryDataFromResponse(response);
  }

  @override
  Future<OdbcCursor> executeCursor(
    String query, {
    List<dynamic>? params,
  }) async {
    if (_isolateClient == null) {
      throw ODBCException('Not connected to any database.');
    }

    final response = await _isolateClient!.request(
      RequestPayload(
        OdbcCommand.executeCursor.name,
        {
          'query': query,
          'params': params,
        },
      ),
    );

    if (response is ErrorPayload) {
      _logStackTrace(response.stackTrace);
      throw ODBCException('Error executing cursor: ${response.data}');
    }

    final cursorId = (response as ResponsePayload).data as int;
    return _IndexedOdbcCursor(
      client: _isolateClient!,
      cursorId: cursorId,
    );
  }

  @override
  Future<List<Map<String, dynamic>>> getTables({
    String? tableName,
    String? catalog,
    String? schema,
    String? tableType,
  }) async {
    if (_isolateClient == null) {
      throw ODBCException('Not connected to any database.');
    }

    final response = await _isolateClient!.request(
      RequestPayload(
        OdbcCommand.getTables.name,
        {
          'tableName': tableName,
          'catalog': catalog,
          'schema': schema,
          'tableType': tableType,
        },
      ),
    );

    if (response is ErrorPayload) {
      _logStackTrace(response.stackTrace);
      throw ODBCException('Error fetching tables: ${response.data}');
    }

    return _getQueryDataFromResponse(response);
  }

  @override
  @Deprecated(
    'tryOdbc exposes low-level synchronous ODBC semantics and will be removed '
    'in a future release. It is not supported in non-blocking mode.',
  )
  int tryOdbc(
    int status, {
    SQLHANDLE? handle,
    int operationType = SQL_HANDLE_STMT,
    void Function()? beforeThrow,
    ODBCException? onException,
  }) {
    _log.warning(
      'tryOdbc is deprecated and not supported in non-blocking mode.',
    );
    return status;
  }

  void _logStackTrace(StackTrace? stackTrace) {
    if (stackTrace != null) {
      _log.severe(null, null, stackTrace);
    }
  }

  List<Map<String, dynamic>> _getQueryDataFromResponse(
    WorkerMessagePayload response,
  ) {
    if (response is! ResponsePayload) {
      throw ODBCException('Invalid response payload type.');
    }

    return (response.data as List)
        .map((e) => Map<String, dynamic>.from(e as Map))
        .toList();
  }
}

class _IndexedOdbcCursor implements OdbcCursor {
  _IndexedOdbcCursor({required this.client, required this.cursorId});

  final IsolateClient client;
  final int cursorId;

  final _log = Logger('_IndexedOdbcCursor');

  @override
  Future<void> close() async {
    try {
      await client.request(
        RequestPayload(
          OdbcCommand.cursorClose.name,
          {'cursorId': cursorId},
        ),
      );
    } on Object catch (e, st) {
      _log.warning('Error closing cursor with ID $cursorId', e, st);
    }
  }

  @override
  Future<CursorResult> next() async {
    final result = await client.request(
      RequestPayload(
        OdbcCommand.cursorNext.name,
        {'cursorId': cursorId},
      ),
    );

    if (result is ErrorPayload) {
      _log.severe(
        null,
        null,
        result.stackTrace,
      );
      throw ODBCException('Error fetching next cursor item: ${result.data}');
    }

    return CursorResult.fromMap(
      Map<String, dynamic>.from(
        (result as ResponsePayload).data as Map,
      ),
    );
  }
}

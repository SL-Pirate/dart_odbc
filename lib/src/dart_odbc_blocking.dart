import 'dart:convert';
import 'dart:ffi' as ffi;

import 'package:dart_odbc/src/dart_odbc.dart';
import 'package:dart_odbc/src/libodbc.dart' as odbc;
import 'package:dart_odbc/src/odbc_cursor/cursor.dart';
import 'package:ffi/ffi.dart';

/// Blocking client implementation for the dart_odbc interface
/// Prefer non blocking client implementation over this,
/// This blocks the main thread
/// Only meant to be used inside isolates
class DartOdbcBlockingClient implements IDartOdbc {
  ffi.Pointer<odbc.DartOdbc>? _odbc;

  @override
  Future<String> connectWithConnectionString(String connectionString) async {
    return await using((arena) {
      final cStr = connectionString.toNativeUtf8(allocator: arena);
      _odbc = odbc.connectOdbcByConnectionString(cStr.cast<ffi.Char>());
      return 'Connected';
    });
  }

  @override
  Future<void> disconnect() async {
    if (_odbc != null) {
      odbc.disconnectOdbc(_odbc!);
    }
  }

  @override
  Future<List<Map<String, dynamic>>> execute(
    String query, {
    List<dynamic>? params,
  }) async {
    return await using(
      (arena) {
        if (_odbc == null) return [];

        final cQuery = query.toNativeUtf8(allocator: arena);
        final cParams = jsonEncode(params ?? []).toNativeUtf8(allocator: arena);
        final response = odbc.execute(_odbc!, cQuery.cast(), cParams.cast());
        try {
          final json = response.cast<Utf8>().toDartString();
          return (jsonDecode(json) as List).cast<Map<String, dynamic>>();
        } finally {
          odbc.freeString(response);
        }
      },
    );
  }

  @override
  Future<OdbcCursor> executeCursor(
    String query, {
    List<dynamic>? params,
  }) async {
    return await using(
      (arena) {
        if (_odbc == null) throw Exception('Invalid State: Not connected!');

        final cQuery = query.toNativeUtf8(allocator: arena);
        final cParams = jsonEncode(params ?? []).toNativeUtf8(allocator: arena);
        final response = odbc.executeCursor(
          _odbc!,
          cQuery.cast(),
          cParams.cast(),
        );

        return DartOdbcCursor._(response);
      },
    );
  }

  @override
  Future<List<Map<String, dynamic>>> getTables({
    String? tableName,
    String? catalog,
    String? schema,
    String? tableType,
  }) async {
    return await using((arena) {
      final cTableName = tableName?.toNativeUtf8(allocator: arena);
      final cCatalog = catalog?.toNativeUtf8(allocator: arena);
      final cSchema = schema?.toNativeUtf8(allocator: arena);
      final cTableType = tableName?.toNativeUtf8(allocator: arena);

      final result = odbc.getTables(
        _odbc!,
        cTableName?.cast() ?? ffi.nullptr,
        cCatalog?.cast() ?? ffi.nullptr,
        cSchema?.cast() ?? ffi.nullptr,
        cTableType?.cast() ?? ffi.nullptr,
      );

      try {
        final json = result.cast<Utf8>().toDartString();
        return (jsonDecode(json) as List).cast<Map<String, dynamic>>();
      } finally {
        odbc.freeString(result);
      }
    });
  }

  @override
  Future<void> connect({
    required String dsn,
    required String username,
    required String password,
  }) async {
    return await using((arena) {
      final cDsn = dsn.toNativeUtf8(allocator: arena);
      final cUsername = username.toNativeUtf8(allocator: arena);
      final cPassword = password.toNativeUtf8(allocator: arena);
      _odbc = odbc.connectOdbcByDsn(
        cDsn.cast(),
        cUsername.cast(),
        cPassword.cast(),
      );
    });
  }
}

/// Implementation of OdbcCursor
class DartOdbcCursor implements OdbcCursor {
  /// default private constructor
  DartOdbcCursor._(this._cursor);

  final ffi.Pointer<odbc.Cursor> _cursor;

  @override
  Future<void> close() async {
    odbc.closeCursor(_cursor);
  }

  @override
  Future<CursorResult> next() async {
    final result = odbc.cursorNext(_cursor);
    if (result.ref.status == odbc.CURSOR_END) {
      return const CursorDone();
    } else if (result.ref.status == odbc.CURSOR_ERROR) {
      throw Exception('ODBC threw error');
      // TODO(isira): pass error messages
    } else {
      try {
        final json = result.ref.data.cast<Utf8>().toDartString();
        return CursorItem((jsonDecode(json) as Map).cast());
      } finally {
        odbc.freeCursorResult(result);
      }
    }
  }
}

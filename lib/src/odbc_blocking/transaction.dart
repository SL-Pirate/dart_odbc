part of 'base.dart';

/// State of the explicit transaction on a connection.
enum _TransactionState {
  /// No explicit transaction, the connection is in autocommit mode.
  none,

  /// Started and not ended yet.
  active,

  /// Ending it failed, so only a rollback is accepted.
  failed,
}

extension on DartOdbcBlockingClient {
  void _requireNoTransaction() {
    if (_transaction != _TransactionState.none) {
      throw ODBCException(
        'A transaction is active, commit, roll back or disconnect first',
      );
    }
  }

  void _beginTransaction() {
    if (!_isConnected) {
      throw ODBCException('Not connected to the database');
    }
    _requireNoTransaction();

    _setAutocommit(SQL_AUTOCOMMIT_OFF);
    _transaction = _TransactionState.active;
  }

  void _commit() {
    if (_transaction == _TransactionState.failed) {
      throw ODBCException(
        'The last commit or rollback did not complete, call rollback first',
      );
    }

    _endTransaction(SQL_COMMIT);
  }

  void _rollback() => _endTransaction(SQL_ROLLBACK);

  void _endTransaction(int completionType) {
    if (_transaction == _TransactionState.none) {
      throw ODBCException('No active transaction');
    }

    // Holds unless both calls below succeed.
    _transaction = _TransactionState.failed;
    _endedTransactions++;

    _tryOdbc(
      _sql.SQLEndTran(SQL_HANDLE_DBC, _hConn, completionType),
      handle: _hConn,
      operationType: SQL_HANDLE_DBC,
    );

    // Only safe once the transaction has ended: turning autocommit on commits
    // whatever is still open.
    try {
      _setAutocommit(SQL_AUTOCOMMIT_ON);
    } on ODBCException catch (e) {
      final outcome =
          completionType == SQL_COMMIT ? 'committed' : 'rolled back';
      e.message = 'The transaction was $outcome, but autocommit could not be '
          'restored: ${e.message}';
      rethrow;
    }

    _transaction = _TransactionState.none;
  }

  void _setAutocommit(int value) {
    _tryOdbc(
      _sql.SQLSetConnectAttrW(
        _hConn,
        SQL_ATTR_AUTOCOMMIT,
        Pointer.fromAddress(value),
        SQL_IS_UINTEGER,
      ),
      handle: _hConn,
      operationType: SQL_HANDLE_DBC,
    );
  }
}

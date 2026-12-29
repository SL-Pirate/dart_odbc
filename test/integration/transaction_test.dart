import 'package:dart_odbc/dart_odbc.dart';
import 'package:test/test.dart';

import '../support/test_database.dart';
import '../test_helper.dart';

void main() {
  // A second connection, always in autocommit mode: it sees only what the
  // connection under test has committed.
  final observer = TestHelper();

  setUpAll(observer.initialize);

  tearDownAll(observer.disconnect);

  final clients = <String, IDartOdbc Function()>{
    'DartOdbc': () => DartOdbc(dsn: observer.dsn),
    'DartOdbcBlockingClient': () => DartOdbcBlockingClient(dsn: observer.dsn),
  };

  for (final MapEntry(key: name, value: createClient) in clients.entries) {
    group(name, () {
      const uid = 2001;
      const otherUid = 2002;

      late TestHelper helper;

      Future<void> connect(TestHelper target) => target.connect(
            username: observer.username,
            password: observer.password,
            database: observer.database,
          );

      Future<void> insert(TestHelper target, [int id = uid]) =>
          target.run(Sql.insertUser, params: [id, 'Tess', 'Test']);

      Future<bool> isCommitted([int id = uid]) async {
        final rows = await observer.run(Sql.selectUserNameById, params: [id]);
        return rows.isNotEmpty;
      }

      setUp(() async {
        for (final id in [uid, otherUid]) {
          await observer.run(Sql.deleteUserById, params: [id]);
        }

        helper = TestHelper(createClient());
        await connect(helper);
      });

      tearDown(() => helper.disconnect());

      test('commits every statement when no transaction is started', () async {
        await insert(helper);

        expect(await isCommitted(), isTrue);
      });

      test('commit makes the changes visible to other connections', () async {
        await helper.odbc.beginTransaction();
        await insert(helper);
        expect(await isCommitted(), isFalse);

        await helper.odbc.commit();
        expect(await isCommitted(), isTrue);
      });

      test('rollback discards the changes', () async {
        await helper.odbc.beginTransaction();
        await insert(helper);
        await helper.odbc.rollback();

        final rows = await helper.run(Sql.selectUserNameById, params: [uid]);
        expect(rows, isEmpty);
        expect(await isCommitted(), isFalse);
      });

      test('autocommit is restored after commit and rollback', () async {
        await helper.odbc.beginTransaction();
        await helper.odbc.commit();
        await insert(helper);
        expect(await isCommitted(), isTrue);

        await helper.odbc.beginTransaction();
        await helper.odbc.rollback();
        await insert(helper, otherUid);
        expect(await isCommitted(otherUid), isTrue);
      });

      test('transactions do not nest', () async {
        await helper.odbc.beginTransaction();
        await insert(helper);
        await expectLater(helper.odbc.beginTransaction(), _throwsException);
        expect(await isCommitted(), isFalse);

        // The first transaction is still usable.
        await helper.odbc.commit();
        expect(await isCommitted(), isTrue);
      });

      test('commit and rollback need an active transaction', () async {
        await expectLater(helper.odbc.commit(), _throwsException);
        await expectLater(helper.odbc.rollback(), _throwsException);

        await helper.odbc.beginTransaction();
        await helper.odbc.commit();
        await expectLater(helper.odbc.commit(), _throwsException);
        await expectLater(helper.odbc.rollback(), _throwsException);
      });

      test('needs a connection', () async {
        final odbc = createClient();

        await expectLater(odbc.beginTransaction(), _throwsException);
        await expectLater(odbc.commit(), _throwsException);
        await expectLater(odbc.rollback(), _throwsException);

        await expectLater(
          odbc.connect(username: 'nobody', password: 'wrong'),
          _throwsException,
        );
        await expectLater(odbc.beginTransaction(), _throwsException);

        await odbc.disconnect();
      });

      test('rollback works after a failed statement', () async {
        await helper.odbc.beginTransaction();
        await insert(helper);
        await expectLater(
          helper.run(Sql.selectFromMissingTable),
          _throwsException,
        );
        await helper.odbc.rollback();
        expect(await isCommitted(), isFalse);

        await insert(helper);
        expect(await isCommitted(), isTrue);
      });

      test('disconnecting rolls back an open transaction', () async {
        await helper.odbc.beginTransaction();
        await insert(helper);
        await helper.disconnect();
        expect(await isCommitted(), isFalse);

        // Would block on the row lock if the connection had been leaked with
        // its transaction still open.
        await insert(observer);
        expect(await isCommitted(), isTrue);
      });

      test('connecting again needs the transaction to end first', () async {
        await helper.odbc.beginTransaction();
        await insert(helper);
        await expectLater(connect(helper), _throwsException);
        await expectLater(
          helper.connectWithConnectionString('DSN=${observer.dsn}'),
          _throwsException,
        );
        expect(await isCommitted(), isFalse);

        // The transaction is still usable.
        await helper.odbc.commit();
        expect(await isCommitted(), isTrue);

        await connect(helper);
        await helper.odbc.beginTransaction();
        await helper.odbc.rollback();
      });

      test('connecting again accounts for calls not awaited', () async {
        final odbc = helper.odbc;

        final calls = Future.wait([odbc.beginTransaction(), insert(helper)])
          ..ignore();
        await expectLater(connect(helper), _throwsException);
        await calls;

        final commit = odbc.commit();
        final begin = odbc.beginTransaction()..ignore();
        await commit;
        await expectLater(connect(helper), _throwsException);
        await begin;
        expect(await isCommitted(), isTrue);

        // A begin that fails does not count.
        await expectLater(odbc.beginTransaction(), _throwsException);
        await odbc.rollback();
        await connect(helper);
      });

      // DartOdbcBlockingClient cannot connect again once disconnected.
      if (name == 'DartOdbc') {
        test('can connect again after dropping a transaction', () async {
          await helper.odbc.beginTransaction();
          await helper.disconnect();

          await connect(helper);
          await helper.odbc.beginTransaction();
          await helper.odbc.rollback();
        });
      }

      Future<void> loseConnectionInTransaction() async {
        final rows = await helper.run(Sql.selectConnectionId);
        final id = int.parse(rows.single['connection_id'] as String);

        await helper.odbc.beginTransaction();
        await insert(helper);
        await observer.run(Sql.killConnection, params: [id]);
      }

      test('disconnects when the connection was lost', () async {
        await loseConnectionInTransaction();

        await helper.disconnect();
        expect(await isCommitted(), isFalse);
      });

      test('a lost connection is reported by commit', () async {
        await loseConnectionInTransaction();

        await expectLater(helper.odbc.commit(), _throwsException);
        await helper.disconnect();
        expect(await isCommitted(), isFalse);
      });

      test(
        'after a failed commit only rollback ends the transaction',
        () async {
          await helper.odbc.beginTransaction();
          await insert(helper);
          await helper.exec(helper.dialect.breakCommit!);
          await expectLater(helper.odbc.commit(), _throwsException);

          await expectLater(helper.odbc.commit(), _throwsException);
          await expectLater(helper.odbc.beginTransaction(), _throwsException);
          // Autocommit is still off.
          await insert(helper);
          expect(await isCommitted(), isFalse);

          await helper.odbc.rollback();
          expect(await isCommitted(), isFalse);

          await insert(helper);
          expect(await isCommitted(), isTrue);
        },
        skip: observer.dialect.breakCommit == null
            ? 'This engine has no deferred constraints'
            : null,
      );

      test('a cursor dropped by rollback does not look exhausted', () async {
        final streaming = TestHelper(createClient());
        await streaming.connectWithConnectionString(
          [
            'DSN=${observer.dsn}',
            'UID=${observer.username}',
            'PWD=${observer.password}',
            observer.dialect.streamingOptions,
          ].join(';'),
        );
        addTearDown(streaming.disconnect);

        await streaming.odbc.beginTransaction();
        final cursor = await streaming.runCursor(Sql.selectSeededUserNames);
        final names = [((await cursor.next()) as CursorItem).value['NAME']];
        try {
          await streaming.odbc.rollback();
        } on Exception {
          // Drivers may refuse to end a transaction that has unread rows.
          await cursor.close();
          await streaming.odbc.rollback();
          return;
        }

        // Drivers may keep the cursor or drop it, but must not hide rows.
        var isReported = false;
        try {
          while (true) {
            final row = await cursor.next();
            if (row is! CursorItem) break;
            names.add(row.value['NAME']);
          }
        } on Exception {
          isReported = true;
        } finally {
          await cursor.close();
        }
        if (!isReported) expect(names, ['Alice', 'Bob']);
      });

      test('calls that are not awaited run in order', () async {
        final odbc = helper.odbc;

        await Future.wait([
          odbc.beginTransaction(),
          insert(helper),
          odbc.rollback(),
          insert(helper, otherUid),
        ]);

        expect(await isCommitted(), isFalse);
        expect(await isCommitted(otherUid), isTrue);
      });

      test('transactions on separate connections are independent', () async {
        final other = TestHelper(createClient());
        await connect(other);
        addTearDown(other.disconnect);

        await helper.odbc.beginTransaction();
        await other.odbc.beginTransaction();
        await insert(helper);
        await insert(other, otherUid);
        await helper.odbc.commit();
        await other.odbc.rollback();

        expect(await isCommitted(), isTrue);
        expect(await isCommitted(otherUid), isFalse);
      });
    });
  }
}

final Matcher _throwsException = throwsA(isA<Exception>());

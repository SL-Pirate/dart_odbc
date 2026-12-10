//
// Created by slpirate on 12/9/26.
//

#pragma once

#define LC "C"
#include "cursor.hpp"
#include "dart_odbc.hpp"

extern LC void freeString(const char *response);

/// Connect to Database using a connection string.
/// Do not call connect when using this method as the connection is automatically handled.
extern LC DartOdbc *connectOdbcByConnectionString(const char *connectionString);

/// Create ODBC instance and load the driver using the given DSN
/// Requires calling connect_odbc.
extern LC DartOdbc *createOdbcByDsn(const char *dsn);

extern LC void connect_odbc(const char *username, const char *password);

extern LC const char *getTables(
    DartOdbc *odbc,
    const char *tableName = nullptr,
    const char *catalog = nullptr,
    const char *schema = nullptr,
    const char *tableTypes = nullptr
);

/// params should be a JSON array
extern LC const char *execute(DartOdbc *odbc, const char *query, const char *params = nullptr);

extern LC Cursor *executeCursor(DartOdbc *odbc, const char *query, const char *params = nullptr);

extern LC void disconnectOdbc(DartOdbc *odbc);

extern LC void freeDartOdbc(const DartOdbc *odbc);

/// cursor related functions
extern LC CursorResult *cursorNext(Cursor *cursor);

extern LC void freeCursorResult(CursorResult *cursorResult);

extern LC void closeCursor(Cursor *cursor);

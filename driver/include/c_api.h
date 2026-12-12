//
// Created by slpirate on 12/9/26.
//

#pragma once

/// Status cursor operation success
#define CURSOR_SUCCESS 0

/// Status cursor operation end (no more data)
#define CURSOR_END 1

/// Status cursor operation error
#define CURSOR_ERROR 2

/// Opaque Cursor class
struct Cursor;

/// ODBC status containing status of the previous operation
struct OdbcStatus {
    /// previous operation has error
    int hasError;

    /// previous operation SQL status
    unsigned char state[6];

    /// previous operation native error
    int nativeError;

    /// previous operation message
    unsigned char message[512];

    /// whether data/message is truncated or not
    int isDataTruncated;
};

#ifndef __cplusplus

/// partial Opaque class for exposing status
struct DartOdbc {
    /// previous operation status
    struct OdbcStatus status;
};

#endif

/// Struct holding the result of the cursor next operation
struct CursorResult {
    /// whether the operation was successful or not
    /// Enum Cursor operation
    /// [CURSOR_ERROR], [CURSOR_SUCCESS], [CURSOR_END]
    int status;

    /// data if [CURSOR_SUCCESS] else nullptr
    const char *data;
};

/// helper function for freeing response data
/// Must be called after each response for proper memory management
void freeString(const char *response);

/// Connect to the database using a connection string rather than a DSN
struct DartOdbc *connectOdbcByConnectionString(const char *connectionString);

/// Connect to the database using the [dsn], [username] and [password]
struct DartOdbc *connectOdbcByDsn(const char *dsn, const char *username, const char *password);

/// Get the table information from the database
const char *getTables(
    struct DartOdbc *odbc,
    const char *tableName,
    const char *catalog,
    const char *schema,
    const char *tableTypes
);

/// execute a SQL query or a command
/// params should be a JSON array
const char *execute(struct DartOdbc *odbc, const char *query, const char *params);

/// Execute a SQL query and stream data using a cursor
struct Cursor *executeCursor(struct DartOdbc *odbc, const char *query, const char *params);

/// Disconnect from the database
void disconnectOdbc(struct DartOdbc *odbc);

/// Free the dart odbc instance to free memory after usage
void freeDartOdbc(const struct DartOdbc *odbc);

/// Get the next value of the cursor
struct CursorResult *cursorNext(const struct Cursor *cursor);

/// free cursor next response. Must be called after every next response from a cursor
void freeCursorResult(const struct CursorResult *cursorResult);

/// Close and free the resources locked by the cursor
void closeCursor(const struct Cursor *cursor);

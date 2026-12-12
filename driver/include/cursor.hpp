//
// Created by slpirate on 12/10/26.
//

#pragma once

#include "dart_odbc.hpp"

#define CURSOR_END 0
#define CURSOR_ERROR 1

typedef std::variant<int, Row> CursorInternalResult;

/// C ABI
struct CursorResult {
    int status;
    const char *data;
};
// end of C ABI

struct Cursor {
    [[nodiscard]] CursorInternalResult next() const;

    explicit Cursor(HSTMT statement);
private:
    HSTMT statement;
    short columnCount;
    std::unique_ptr<std::vector<std::string>> columns;
    std::unique_ptr<std::vector<SQLSMALLINT>> columnTypes;
};

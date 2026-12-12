//
// Created by slpirate on 12/10/26.
//

#pragma once

#include "dart_odbc.hpp"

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

    ~Cursor();
private:
    HSTMT statement;
    short columnCount;
    std::unique_ptr<std::vector<std::string>> columns;
    std::unique_ptr<std::vector<SQLSMALLINT>> columnTypes;
};

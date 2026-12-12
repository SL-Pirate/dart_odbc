//
// Created by slpirate on 12/10/26.
//

#pragma once

#include <memory>

#include "dart_odbc.hpp"

typedef std::variant<int, Row> CursorInternalResult;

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

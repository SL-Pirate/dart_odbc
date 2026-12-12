//
// Created by slpirate on 12/10/26.
//

#include "cursor.hpp"

#include <sqlext.h>

#include <utility>

#include "c_api.h"
#include "dart_odbc.hpp"

#define COLUMN_NAME_BUFFER_SIZE 1024

Cursor::Cursor(const HSTMT statement) {
    this->statement = statement;

    // getting result columns count
    this->columnCount = 0;
    auto result = SQLNumResultCols(statement, &columnCount);
    auto status = DartOdbc::getStatus(result, SQL_HANDLE_STMT, statement);
    if (status.hasError) return;

    // getting result columns
    this->columns = std::make_unique<std::vector<std::string> >(columnCount);
    this->columnTypes = std::make_unique<std::vector<SQLSMALLINT> >(columnCount);
    SQLCHAR columnNameBuffer[COLUMN_NAME_BUFFER_SIZE];
    SQLSMALLINT columnSize = 0;
    SQLSMALLINT dataType = 0;
    for (int i = 0; i < columnCount; ++i) {
        result = SQLDescribeCol(
            statement,
            i + 1,
            columnNameBuffer,
            sizeof(columnNameBuffer),
            &columnSize,
            &dataType,
            nullptr,
            nullptr,
            nullptr
        );
        status = DartOdbc::getStatus(result, SQL_HANDLE_STMT, statement);
        if (status.hasError) {
            return;
        }

        columns->emplace_back("");
        (*columns)[i].insert((*columns)[i].end(), columnNameBuffer, columnNameBuffer + columnSize);
        columnTypes->push_back(dataType);
    }
}

CursorInternalResult Cursor::next() const {
    SQLRETURN result;
    while ((result = SQLFetch(statement)) != SQL_NO_DATA) {
        std::unordered_map<std::string, CellType> row;
        for (int i = 0; i < columnCount; ++i) {
            auto status = DartOdbc::getStatus(result, SQL_HANDLE_STMT, statement);
            if (status.hasError) {
                return CURSOR_ERROR;
            }

            CellType value;
            SQLLEN indicator = 0;

            switch (DartOdbc::getCTypeBySqlType((*columnTypes)[i])) {
                case SQL_C_SBIGINT: {
                    SQLBIGINT buffer = 0;

                    result = SQLGetData(
                        statement, i + 1, SQL_C_SBIGINT,
                        &buffer, sizeof(buffer), &indicator
                    );

                    if (SQL_SUCCEEDED(result)) {
                        value = static_cast<int64_t>(buffer);
                    }

                    break;
                }

                case SQL_C_DOUBLE: {
                    SQLDOUBLE buffer = 0;

                    result = SQLGetData(
                        statement, i + 1, SQL_C_DOUBLE,
                        &buffer, sizeof(buffer), &indicator
                    );

                    if (SQL_SUCCEEDED(result)) {
                        value = static_cast<double>(buffer);
                    }

                    break;
                }

                case SQL_C_BIT: {
                    SQLCHAR buffer = 0;

                    result = SQLGetData(
                        statement, i + 1, SQL_C_BIT,
                        &buffer, sizeof(buffer), &indicator
                    );

                    if (SQL_SUCCEEDED(result)) {
                        value = buffer != 0;
                    }

                    break;
                }

                default: {
                    SQLCHAR buffer[4096] = {};
                    std::string str;

                    do {
                        result = SQLGetData(
                            statement, i + 1, SQL_C_CHAR,
                            buffer, sizeof(buffer), &indicator
                        );

                        if (result == SQL_NO_DATA) {
                            result = SQL_SUCCESS;
                            break;
                        }

                        if (!SQL_SUCCEEDED(result)) {
                            return CURSOR_ERROR;
                        }

                        if (indicator == SQL_NULL_DATA) {
                            break;
                        }

                        str.append(
                            reinterpret_cast<const char *>(buffer)
                        );
                    } while (result == SQL_SUCCESS_WITH_INFO);

                    value = std::move(str);
                    break;
                }
            }

            if (SQL_SUCCEEDED(result) && indicator == SQL_NULL_DATA) {
                value = nullptr;
            }


            status = DartOdbc::getStatus(result, SQL_HANDLE_STMT, statement);
            if (status.hasError) {
                return CURSOR_ERROR;
            }

            row[(*columns)[i]] = value;
        }

        return row;
    }

    return CURSOR_END;
}

Cursor::~Cursor() {
    SQLFreeHandle(SQL_HANDLE_STMT, statement);
}

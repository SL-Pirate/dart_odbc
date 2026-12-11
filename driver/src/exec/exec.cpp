//
// Created by slpirate on 12/10/26.
//

#include "exec.hpp"

#include <sqlext.h>

#include "dart_odbc.hpp"

#define COLUMN_NAME_BUFFER_SIZE 1024

std::optional<std::vector<Row> > DartOdbc::execute(std::string query, std::vector<CellType> params) {
    if (env == nullptr || connection == nullptr) {
        status = OdbcStatus{.hasError = true, .message = "Not connected"};
    }

    auto statementOpt = getStatement();
    if (!statementOpt.has_value()) {
        return std::nullopt;
    }
    auto statement = statementOpt.value();
    SQLRETURN result;

    std::vector<ParameterBuffer> buffers(params.size());
    for (size_t i = 0; i < params.size(); ++i) {
        auto &param = params[i];
        auto &[indicator, integer, floating, boolean] = buffers[i];

        SQLPOINTER valuePtr = nullptr;
        SQLLEN bufferLength = 0;
        SQLULEN columnSize = 0;

        std::visit([&]<typename T0>(T0 &value) {
            using T = std::decay_t<T0>;

            if constexpr (std::is_same_v<T, std::nullptr_t>) {
                indicator = SQL_NULL_DATA;
                columnSize = 1;
            } else if constexpr (std::is_same_v<T, std::string>) {
                valuePtr = value.data();
                bufferLength = value.size() + 1;
                indicator = value.size();
                columnSize = std::max<size_t>(1, value.size());
            } else if constexpr (std::is_same_v<T, int64_t>) {
                integer = value;
                valuePtr = &integer;
                bufferLength = sizeof(SQLBIGINT);
                columnSize = 19;
            } else if constexpr (std::is_same_v<T, double>) {
                floating = value;
                valuePtr = &floating;
                bufferLength = sizeof(SQLDOUBLE);
                columnSize = 15;
            } else if constexpr (std::is_same_v<T, bool>) {
                boolean = value ? 1 : 0;
                valuePtr = &boolean;
                bufferLength = sizeof(SQLCHAR);
                columnSize = 1;
            }
        }, param);

        result = SQLBindParameter(
            statement,
            static_cast<SQLUSMALLINT>(i + 1),
            SQL_PARAM_INPUT,
            getCTypeByCellType(param), // NOLINT(*-narrowing-conversions)
            getSQLTypeByCellType(param), // NOLINT(*-narrowing-conversions)
            columnSize,
            0,
            valuePtr,
            bufferLength,
            &indicator
        );

        status = getStatus(result, SQL_HANDLE_STMT, statement);
        if (status.hasError) {
            return std::nullopt;
        }
    }

    result = SQLExecDirect(statement, reinterpret_cast<SQLCHAR *>(query.data()), SQL_NTS);
    status = getStatus(result, SQL_HANDLE_STMT, statement);

    auto rows = getResultBulk(statement);

    SQLFreeHandle(SQL_HANDLE_STMT, statement);
    return rows;
}

std::optional<std::vector<Row> > DartOdbc::getResultBulk(HSTMT statement) {
    std::vector<Row> rows;

    // getting result columns count
    short columnCount = 0;
    auto result = SQLNumResultCols(statement, &columnCount);
    status = getStatus(result, SQL_HANDLE_STMT, statement);
    if (status.hasError) return std::nullopt;

    // getting result columns
    std::vector<std::string> columns(columnCount);
    std::vector<SQLSMALLINT> dataTypes(columnCount);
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
        status = getStatus(result, SQL_HANDLE_STMT, statement);
        if (status.hasError) {
            return std::nullopt;
        }

        columns.emplace_back("");
        columns[i].insert(columns[i].end(), columnNameBuffer, columnNameBuffer + columnSize);
        dataTypes.push_back(dataType);
    }

    while ((result = SQLFetch(statement)) != SQL_NO_DATA) {
        std::unordered_map<std::string, CellType> row;
        for (int i = 0; i < columnCount; ++i) {
            status = getStatus(result, SQL_HANDLE_STMT, statement);
            if (status.hasError) {
                return std::nullopt;
            }

            CellType value;
            SQLLEN indicator = 0;

            switch (getCTypeBySqlType(dataTypes[i])) {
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
                            return std::nullopt;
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


            status = getStatus(result, SQL_HANDLE_STMT, statement);
            if (status.hasError) {
                return std::nullopt;
            }

            row[columns[i]] = value;
        }
        rows.push_back(row);
    }

    return rows;
}

//
// Created by slpirate on 12/10/26.
//


#include <sqlext.h>
#include <utility>

#include "exec.hpp"
#include "cursor.hpp"
#include "c_api.h"
#include "dart_odbc.hpp"

std::optional<std::vector<Row> > DartOdbc::execute(std::string query, std::vector<CellType> params) {
    if (env == nullptr || connection == nullptr) {
        status = OdbcStatus{.hasError = true, .message = "Not connected"};
    }

    // freed inside cursor used in the getBulk method
    const auto statementOpt = getStatement();
    if (!statementOpt.has_value()) {
        return std::nullopt;
    }
    const auto statement = statementOpt.value();

    runQuery(statement, std::move(query), std::move(params));

    return getResultBulk(statement);
}

Cursor *DartOdbc::createCursor(std::string query, std::vector<CellType> params) {
    if (env == nullptr || connection == nullptr) {
        status = OdbcStatus{.hasError = true, .message = "Not connected"};
    }

    const auto statementOpt = getStatement();
    if (!statementOpt.has_value()) {
        return nullptr;
    }
    const auto statement = statementOpt.value();

    runQuery(statement, std::move(query), std::move(params));

    return new Cursor(statement);
}

void DartOdbc::runQuery(const HSTMT statement, std::string query, std::vector<CellType> params) {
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

        const auto result = SQLBindParameter(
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
            return;
        }
    }

    const auto result = SQLExecDirect(statement, reinterpret_cast<SQLCHAR *>(query.data()), SQL_NTS);
    status = getStatus(result, SQL_HANDLE_STMT, statement);
}

std::optional<std::vector<Row> > DartOdbc::getResultBulk(HSTMT statement) {
    std::vector<Row> rows;

    const auto cursor = std::make_unique<Cursor>(statement);

    while (true) {
        if (CursorInternalResult resultVariant = cursor->next(); std::holds_alternative<int>(resultVariant)) {
            if (const auto result = std::get<int>(resultVariant); result == CURSOR_END) {
                break;
            }
        } else {
            rows.push_back(std::get<Row>(resultVariant));
        }
    }

    return rows;
}

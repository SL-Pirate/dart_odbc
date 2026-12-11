//
// Created by slpirate on 12/11/26.
//

#include "dart_odbc.hpp"

static SQLCHAR *optionalToSqlChar(const std::optional<std::string> &item) {
    return item
            .transform([](std::string value) { return reinterpret_cast<SQLCHAR *>(value.data()); })
            .value_or(nullptr);
}

std::optional<std::vector<Row> > DartOdbc::getTables(
    const std::optional<std::string> &tableName,
    const std::optional<std::string> &catalog,
    const std::optional<std::string> &schema,
    const std::optional<std::string> &tableType
) {
    const auto statementOpt = getStatement();
    if (!statementOpt.has_value()) {
        return std::nullopt;
    }
    const auto statement = statementOpt.value();

    auto result = SQLTables(
        statement,
        optionalToSqlChar(catalog),
        SQL_NTS,
        optionalToSqlChar(schema),
        SQL_NTS,
        optionalToSqlChar(tableName),
        SQL_NTS,
        optionalToSqlChar(tableType),
        SQL_NTS
    );

    status = getStatus(result, SQL_HANDLE_STMT, statement);
    if (status.hasError) {
        return std::nullopt;
    }

    auto rows = getResultBulk(statement);
    SQLFreeHandle(SQL_HANDLE_STMT, statement);

    return rows;
}

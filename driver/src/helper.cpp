//
// Created by slpirate on 12/10/26.
//

#include <sqlext.h>
#include <sqltypes.h>
#include <stdexcept>

#include "dart_odbc.hpp"

OdbcStatus DartOdbc::getStatus(
    const SQLRETURN result,
    const SQLSMALLINT type,
    // ReSharper disable once CppParameterMayBeConst
    SQLHANDLE handle
) {
    if (result == SQL_SUCCESS) return OdbcStatus{.hasError = false};

    auto odbcStatus = OdbcStatus{};
    SQLSMALLINT messageLength = 0;

    for (SQLSMALLINT record = 1;
         SQL_SUCCEEDED(SQLGetDiagRec(type, handle, record, odbcStatus.state,
             &odbcStatus.nativeError, odbcStatus.message, sizeof(odbcStatus.message),
             &messageLength));
         ++record) {
        if (std::string_view(reinterpret_cast<const char *>(odbcStatus.state), 5) == "01004") {
            odbcStatus.isDataTruncated = true;
        }
         }

    if (result == SQL_SUCCESS_WITH_INFO) {
        odbcStatus.hasError = false;
        return odbcStatus;
    }

    odbcStatus.hasError = true;
    return odbcStatus;
}

int DartOdbc::getCTypeByCellType(const CellType &cellType) {
    if (std::holds_alternative<std::nullptr_t>(cellType))
        return SQL_C_CHAR;

    if (std::holds_alternative<std::string>(cellType))
        return SQL_C_CHAR;

    if (std::holds_alternative<int64_t>(cellType))
        return SQL_C_SBIGINT;

    if (std::holds_alternative<double>(cellType))
        return SQL_C_DOUBLE;

    if (std::holds_alternative<bool>(cellType))
        return SQL_C_BIT;

    throw std::invalid_argument("Unsupported cell type");
}

int DartOdbc::getSQLTypeByCellType(const CellType &cellType) {
    if (std::holds_alternative<std::nullptr_t>(cellType))
        return SQL_VARCHAR;

    if (std::holds_alternative<std::string>(cellType))
        return SQL_VARCHAR;

    if (std::holds_alternative<int64_t>(cellType))
        return SQL_BIGINT;

    if (std::holds_alternative<double>(cellType))
        return SQL_DOUBLE;

    if (std::holds_alternative<bool>(cellType))
        return SQL_BIT;

    throw std::invalid_argument("Unsupported cell type");
}

SQLSMALLINT DartOdbc::getCTypeBySqlType(SQLSMALLINT sqlType) {
    switch (sqlType) {
        // Strings
        case SQL_CHAR:
        case SQL_VARCHAR:
        case SQL_LONGVARCHAR:
            return SQL_C_CHAR;

            // Unicode strings
        case SQL_WCHAR:
        case SQL_WVARCHAR:
        case SQL_WLONGVARCHAR:
            return SQL_C_WCHAR;

            // Integers
        case SQL_TINYINT:
            return SQL_C_STINYINT;

        case SQL_SMALLINT:
            return SQL_C_SSHORT;

        case SQL_INTEGER:
            return SQL_C_SLONG;

        case SQL_BIGINT:
            return SQL_C_SBIGINT;

            // Floating point
        case SQL_REAL:
            return SQL_C_FLOAT;

        case SQL_FLOAT:
        case SQL_DOUBLE:
            return SQL_C_DOUBLE;

            // Exact numeric values
        case SQL_DECIMAL:
        case SQL_NUMERIC:
            return SQL_C_CHAR;

            // Boolean
        case SQL_BIT:
            return SQL_C_BIT;

            // Binary
        case SQL_BINARY:
        case SQL_VARBINARY:
        case SQL_LONGVARBINARY:
            return SQL_C_BINARY;

            // Date and time
        case SQL_DATE:
        case SQL_TYPE_DATE:
            return SQL_C_TYPE_DATE;

        case SQL_TIME:
        case SQL_TYPE_TIME:
            return SQL_C_TYPE_TIME;

        case SQL_TIMESTAMP:
        case SQL_TYPE_TIMESTAMP:
            return SQL_C_TYPE_TIMESTAMP;

            // GUID
        case SQL_GUID:
            return SQL_C_GUID;

            // Unknown or driver-specific types
        default:
            return SQL_C_CHAR;
    }
}

std::optional<SQLHSTMT> DartOdbc::getStatement() {
    SQLHSTMT statement;
    const SQLRETURN result = SQLAllocHandle(SQL_HANDLE_STMT, connection, &statement);
    status = getStatus(result, SQL_HANDLE_DBC, connection);
    if (status.hasError) {
        return std::nullopt;
    }

    return statement;
}

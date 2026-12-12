//
// Created by slpirate on 12/9/26.
//

#pragma once

#include <memory>
#include <optional>
#include <sql.h>
#include <sqltypes.h>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

struct Cursor;

typedef std::variant<nullptr_t, std::string, int64_t, double, bool> CellType;
typedef std::unordered_map<std::string, CellType> Row;

struct OdbcStatus {
    bool hasError;
    SQLCHAR state[6];
    SQLINTEGER nativeError;
    SQLCHAR message[SQL_MAX_MESSAGE_LENGTH];
    bool isDataTruncated;

    static OdbcStatus success() {
        return OdbcStatus{.hasError = false};
    }
};

struct UsernamePassword {
    std::string dsn;
    std::string username;
    std::string password;
};

struct DartOdbc {
    std::variant<std::string, UsernamePassword> credentials;

    SQLHENV env = SQL_NULL_HENV;
    SQLHDBC connection = SQL_NULL_HDBC;
    OdbcStatus status = OdbcStatus::success();

    void connect();

    void disconnect();

    std::optional<std::vector<Row> > execute(std::string query, std::vector<CellType> params);

    void runQuery(HSTMT statement, std::string query, std::vector<CellType> params);

    Cursor *createCursor(std::string query, std::vector<CellType> params);

    std::optional<std::vector<Row> > getTables(
        const std::optional<std::string>& tableName,
        const std::optional<std::string>& catalog,
        const std::optional<std::string>& schema,
        const std::optional<std::string>& tableType
    );

    std::optional<SQLHSTMT> getStatement();

    static OdbcStatus getStatus(
        SQLRETURN result,
        SQLSMALLINT type,
        SQLHANDLE handle
    );

    static std::optional<std::vector<Row> > getResultBulk(HSTMT statement);

    static int getCTypeByCellType(const CellType &cellType);

    static int getSQLTypeByCellType(const CellType &cellType);

    static SQLSMALLINT getCTypeBySqlType(SQLSMALLINT type);
};

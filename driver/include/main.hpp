//
// Created by slpirate on 12/9/26.
//

#pragma once

#include <memory>
#include <sql.h>
#include <sqltypes.h>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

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

struct DartOdbc {
    std::string dsn;
    SQLHENV env = SQL_NULL_HENV;
    SQLHDBC connection = SQL_NULL_HDBC;
    OdbcStatus status = OdbcStatus::success();

    void connect();

    std::vector<Row> execute(std::string query);

    static OdbcStatus getStatus(
        SQLRETURN result,
        SQLSMALLINT type,
        SQLHANDLE handle
    );
};

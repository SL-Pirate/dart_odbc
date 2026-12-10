//
// Created by slpirate on 12/9/26.
//

#include "main.hpp"

#include <sql.h>
#include <sqlext.h>
#include <sqltypes.h>

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string_view>

std::vector<Row> DartOdbc::execute(std::string query) {
    std::vector<Row> result;
    Row row1;
    row1["number"] = 1;
    row1["name"] = "Isira Herath";
    result.push_back(row1);
    return result;
}

void DartOdbc::connect() {
    SQLRETURN result = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &env);
    if (status = getStatus(result, SQL_HANDLE_ENV, env); status.hasError) {
        return;
    }

    result = SQLSetEnvAttr(env, SQL_ATTR_ODBC_VERSION, reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3_80), 0);
    if (status = getStatus(result, SQL_HANDLE_ENV, env); status.hasError) {
        return;
    }

    result = SQLAllocHandle(SQL_HANDLE_DBC, env, &connection);
    if (status = getStatus(result, SQL_HANDLE_ENV, env); status.hasError) {
        return;
    }

    result = SQLDriverConnect(
        connection,
        nullptr,
        reinterpret_cast<SQLCHAR *>(dsn.data()),
        SQL_NTS,
        nullptr,
        0,
        nullptr,
        SQL_DRIVER_NOPROMPT
    );

    status = getStatus(result, SQL_HANDLE_DBC, connection);
}

OdbcStatus DartOdbc::getStatus(
    const SQLRETURN result,
    const SQLSMALLINT type,
    SQLHANDLE handle
) {
    if (result == SQL_SUCCESS) return OdbcStatus::success();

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

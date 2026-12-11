//
// Created by slpirate on 12/9/26.
//

#include "dart_odbc.hpp"

#include <sql.h>
#include <sqlext.h>
#include <sqltypes.h>

#include <iostream>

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

    if (std::holds_alternative<std::string>(credentials)) {
        result = SQLDriverConnect(
            connection,
            nullptr,
            reinterpret_cast<SQLCHAR *>(std::get<std::string>(credentials).data()),
            SQL_NTS,
            nullptr,
            0,
            nullptr,
            SQL_DRIVER_NOPROMPT
        );
    } else {
        auto [dsn, username, password] = std::get<UsernamePassword>(credentials);
        result = SQLConnect(
            connection,
            reinterpret_cast<SQLCHAR *>(dsn.data()),
            SQL_NTS,
            reinterpret_cast<SQLCHAR *>(username.data()),
            SQL_NTS,
            reinterpret_cast<SQLCHAR *>(password.data()),
            SQL_NTS
        );
    }

    status = getStatus(result, SQL_HANDLE_DBC, connection);
}

void DartOdbc::disconnect() {
    auto result = SQLDisconnect(connection);
    status = getStatus(result, SQL_HANDLE_DBC, connection);

    result = SQLFreeHandle(SQL_HANDLE_DBC, connection);
    status = getStatus(result, SQL_HANDLE_ENV, env);

    result = SQLFreeEnv(env);
    status = getStatus(result, SQL_HANDLE_DBC, connection);
}

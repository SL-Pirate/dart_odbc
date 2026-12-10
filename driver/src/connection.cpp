//
// Created by slpirate on 12/9/26.
//

#include "dart_odbc.hpp"

#include <sql.h>
#include <sqlext.h>
#include <sqltypes.h>

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string_view>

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

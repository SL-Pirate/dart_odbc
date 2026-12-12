//
// Created by slpirate on 12/9/26.
//

#include <c_api.h>
#include <stdio.h>

#include "cursor.hpp"
#include "dart_odbc.hpp"

int main() {
    // const auto odbc = connectOdbcByConnectionString(
    //     "Driver={PostgreSQL Unicode};Server=127.0.0.1;Port=5432;Database=odbctest;Uid=odbc;Pwd=odbc_dev_pw;"
    // );
    const auto odbc = connectOdbcByDsn("pgtest", "odbc", "odbc_dev_pw");

    printf("%s\n", odbc->status.message);

    // const auto result = execute(odbc, "SELECT * FROM TEST;");
    // const auto result = getTables(odbc);

    // printf(
    //     "connection: has error: %hhd, message: %s & state: %s, & result = %s\n",
    //     odbc->status.hasError,
    //     odbc->status.message,
    //     odbc->status.state,
    //     result
    // );

    const auto cursor = executeCursor(odbc, "SELECT * FROM TEST;", nullptr);

    while (true) {
        const auto result = cursorNext(cursor);

        if (result->status == CURSOR_END) {
            break;
        }
        if (result->status == CURSOR_ERROR) {
            continue;
        }

        printf("%s\n", result->data);
    }

    closeCursor(cursor);
}

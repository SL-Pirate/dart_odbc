//
// Created by slpirate on 12/9/26.
//

#include <c_api.h>
#include <stdio.h>

int main() {
    auto odbc = dart_odbc_connect(
        "Driver={PostgreSQL Unicode};Server=127.0.0.1;Port=5432;Database=odbctest;Uid=odbc;Pwd=odbc_dev_pw;");

    printf("connection: has error: %s, message: %s & state: %s\n", odbc->status.hasError ? "true" : "false",
           odbc->status.message, odbc->status.state);
}

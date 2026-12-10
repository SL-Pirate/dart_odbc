//
// Created by slpirate on 12/9/26.
//

#include "c_api.h"

#include <glaze/glaze.hpp>

#include "main.hpp"

extern LC const char *execute(DartOdbc* odbc, const char *query) {
    const std::vector<Row> response = odbc->execute(query);
    const std::string result = glz::write_json(response).value_or("");
    const auto result1 = new char[result.size() + 1];
    std::ranges::copy(result, result1);
    return result1;
}

extern LC void freeString(const char *response) {
    delete[] response;
}

extern LC DartOdbc *dart_odbc_connect(const char *connectionString) {
    const auto odbc = new DartOdbc{.dsn = connectionString};
    odbc->connect();
    return odbc;
}

void freeDartOdbc(const DartOdbc *odbc) {
    delete odbc;
}

void freeOdbcStatus(const OdbcStatus *status) {
    delete status;
}

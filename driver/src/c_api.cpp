//
// Created by slpirate on 12/9/26.
//

#include "c_api.h"

#include <glaze/glaze.hpp>

#include "dart_odbc.hpp"

const char *execute(DartOdbc *odbc, const char *query, const char *params) {
    std::string params_str(params == nullptr ? "{}" : params);
    const std::vector<CellType> params_parsed = glz::read_json<std::vector<CellType> >(params_str).value_or({});
    const std::optional<std::vector<Row> > response = odbc->execute(query, params_parsed);
    std::shared_ptr<std::string> result;
    if (response.has_value()) {
        if (auto res = glz::write_json(response); res.has_value()) {
            result = std::make_shared<std::string>(res.value());
        }
    }
    if (result == nullptr) {
        return nullptr;
    }

    const auto result1 = new char[result->size() + 1];
    std::ranges::copy(*result, result1);
    return result1;
}

void freeString(const char *response) {
    delete[] response;
}

DartOdbc *connectOdbcByConnectionString(const char *connectionString) {
    const auto odbc = new DartOdbc{.credentials = connectionString};
    odbc->connect();
    return odbc;
}

DartOdbc *connectOdbcByDsn(const char *dsn, const char *username, const char *password) {
    const auto odbc = new DartOdbc{
        .credentials = UsernamePassword{.dsn = dsn, .username = username, .password = password}
    };
    odbc->connect();
    return odbc;
}

void disconnectOdbc(DartOdbc *odbc) {
    odbc->disconnect();
}

void freeDartOdbc(const DartOdbc *odbc) {
    delete odbc;
}

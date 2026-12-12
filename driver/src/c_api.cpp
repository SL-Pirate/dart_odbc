//
// Created by slpirate on 12/9/26.
//

#include "c_api.h"

#include <glaze/glaze.hpp>

#include "cursor.hpp"
#include "dart_odbc.hpp"

static const char *resultToJson(std::variant<Row, std::vector<Row> > value) {
    auto res_json = glz::write_json(value);
    if (!res_json.has_value()) return nullptr;
    const auto result = new char[res_json->size() + 1];
    std::ranges::copy(*res_json, result);
    return result;
}

const char *execute(DartOdbc *odbc, const char *query, const char *params) {
    std::string params_str(params == nullptr ? "{}" : params);
    const std::vector<CellType> paramsParsed = glz::read_json<std::vector<CellType> >(params_str).value_or({});
    const std::optional<std::vector<Row> > response = odbc->execute(query, paramsParsed);
    if (!response.has_value()) {
        return nullptr;
    }

    return resultToJson(response.value());
}

Cursor *executeCursor(DartOdbc *odbc, const char *query, const char *params) {
    std::string params_str(params == nullptr ? "{}" : params);
    const std::vector<CellType> paramsParsed = glz::read_json<std::vector<CellType> >(params_str).value_or({});
    return odbc->createCursor(query, paramsParsed);
}

static std::optional<std::string> constCharToOptionalString(const char *input) {
    if (input == nullptr) return std::nullopt;

    return input;
}

const char *getTables(
    DartOdbc *odbc,
    const char *tableName,
    const char *catalog,
    const char *schema,
    const char *tableTypes
) {
    const auto tables = odbc->getTables(
        constCharToOptionalString(tableName),
        constCharToOptionalString(catalog),
        constCharToOptionalString(schema),
        constCharToOptionalString(tableTypes)
    );
    if (!tables.has_value()) {
        return nullptr;
    }

    return resultToJson(tables.value());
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

CursorResult *cursorNext(const Cursor *cursor) {
    auto next = cursor->next();

    if (std::holds_alternative<Row>(next)) {
        return new CursorResult{.status = CURSOR_SUCCESS, .data = resultToJson(std::get<Row>(next))};
    }

    return new CursorResult{.status = std::get<int>(next)};
}

void closeCursor(const Cursor *cursor) {
    delete cursor;
}

void disconnectOdbc(DartOdbc *odbc) {
    odbc->disconnect();
}

void freeCursorResult(const CursorResult *result) {
    delete result;
}

void freeDartOdbc(const DartOdbc *odbc) {
    delete odbc;
}

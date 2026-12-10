//
// Created by slpirate on 12/9/26.
//

#pragma once

#define LC "C"
#include "main.hpp"

extern LC const char *execute(DartOdbc *odbc, const char *query);

extern LC void freeString(const char *response);

extern LC DartOdbc* dart_odbc_connect(const char* connectionString);

extern LC void freeDartOdbc(const DartOdbc* odbc);

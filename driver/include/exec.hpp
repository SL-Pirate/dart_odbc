//
// Created by slpirate on 12/10/26.
//

#pragma once

#include <sqltypes.h>

struct ParameterBuffer {
    SQLLEN indicator = 0;
    SQLBIGINT integer = 0;
    SQLDOUBLE floating = 0;
    SQLCHAR boolean = 0;
};

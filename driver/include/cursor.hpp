//
// Created by slpirate on 12/10/26.
//

#pragma once

#define CURSOR_STATUS_DONE 0
#define CURSOR_STATUS_DATA 1

struct  CursorResult {
    int status;
    const char *data;
};

struct  Cursor {
    CursorResult *next();
};

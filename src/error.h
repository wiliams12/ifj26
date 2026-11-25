// Hana Vymazalová - xvymazh00
// error.h - error codes and a simple error exit function

#ifndef ERROR_H
#define ERROR_H

#include <stdio.h>
#include <stdlib.h>

typedef enum {
    ERR_NONE = 0,
    ERR_LEX = 1,
    ERR_SYNTAX = 2,

    // semantic errors
    ERR_UNDEFINED = 3,
    ERR_REDEFINED = 4,
    ERR_ARGUMENTS = 5,
    ERR_TYPE = 6,
    ERR_ASSIGN = 7,

    ERR_OTHER = 10,
    ERR_INTERNAL = 99,

} ErrorCode;

/* USAGE (arguments explanation):
mssg = write your error message, for example Missing syntax
code = in error.h find the corresponding error code, for the example above its
err_SYNTAX line = on which line the error occurs */

// static inline allows using error.h without error.c
static inline void error_exit(const char *mssg, ErrorCode code, int line) {
    fprintf(stderr, "%s, error code %d, line %d.\n", mssg, code, line);
    exit(code);
}

#endif

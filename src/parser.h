#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include <stdbool.h>
#include "scanner.h"


typedef struct {
    FILE *input;
    struct Token current_token;
    struct Token lookahead_token;
    bool has_current;
    bool has_lookahead;
} Parser;

#endif
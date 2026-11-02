//Marco Suga - xsugama00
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

//defining functions:
void parser_init(Parser *parser, FILE *input);
const struct Token *parser_peek(const Parser *parser);
void parser_advance(Parser *parser);
void parser_free(Parser *parser);

#endif
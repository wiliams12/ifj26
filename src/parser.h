//Marco Suga - xsugama00
#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include <stdbool.h>
#include "scanner.h"
#include "error.h"
#include "ast.h"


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
ErrorCode parser_advance(Parser *parser);
void parser_free(Parser *parser);

bool parser_check(const Parser *parser, enum token_type type);
bool parser_match(Parser *parser, enum token_type type);
ErrorCode parser_expect(Parser *parser, enum token_type type);

ErrorCode parse_program(Parser *parser, ASTNode **root);
ErrorCode parse_function_call(Parser *parser, ASTNode **node);
ErrorCode parse_if(Parser *parser, ASTNode **node);


#endif
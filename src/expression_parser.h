#ifndef EXPRESSION_PARSER_H
#define EXPRESSION_PARSER_H

#include "parser.h"

ErrorCode parse_expression(Parser *parser, ASTNode **node);
ErrorCode parse_term(Parser *parser, ASTNode **node);

#endif
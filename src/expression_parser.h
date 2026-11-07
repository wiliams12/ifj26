// Marco Suga - xsugama00
#ifndef EXPRESSION_PARSER_H
#define EXPRESSION_PARSER_H

#include "parser.h"
#include "ast.h"
#include "error.h"

ErrorCode parse_expression(Parser *parser, ASTNode **node);

#endif
//Marco Suga - xsugama00

#ifndef PARSER_STACK_H
#define PARSER_STACK_H

#include <stdbool.h>
#include <stddef.h>

#include "ast.h"

typedef enum{
    PARSER_STACK_TERMINAL,
    PARSER_STACK_NONTERMINAL
}ParserStackItemType;

typedef struct{
    ParserStackItemType type;
    //for type == PARSER_STACK_TERMINAL
    enum token_type token;
    //for type == PARSER_STACK_NONTERMINAL
    bool is_unary;
    //for determining wether is unary
    ASTNode *node;
}ParserStackItem;

typedef struct{
    ParserStackItem *items;
    size_t size;
    size_t capacity;
}ParserStack;


bool parser_stack_init(ParserStack *stack);
void parser_stack_free(ParserStack *stack);

bool parser_stack_push_terminal(ParserStack *stack, enum token_type token, bool is_unary);

bool parser_stack_push_node(ParserStack *stack, ASTNode *node);

bool parser_stack_pop(ParserStack *stack, ParserStackItem *out_item);

bool parser_stack_top(const ParserStack *stack, ParserStackItem *out_item);

bool parser_stack_is_empty(const ParserStack *stack);

bool parser_stack_peek(const ParserStack *stack, size_t depth, ParserStackItem *out_item);

bool parser_stack_top_terminal(const ParserStack *stack, ParserStackItem *out_item);

#endif
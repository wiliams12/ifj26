//Marco Suga - xsugama00

#include "parser_stack.h"
#include <stdlib.h>

#define INITIAL_CAPACITY 16

//double the size of stack to fit more elements
static bool parser_stack_grow(ParserStack *stack)
{
    size_t new_capacity = stack->capacity * 2;

    ParserStackItem *new_items =
        realloc(stack->items, new_capacity * sizeof(*new_items));

    if (new_items == NULL) {
        return false;
    }

    stack->items = new_items;
    stack->capacity = new_capacity;

    return true;
}

//initialize stack
bool parser_stack_init(ParserStack *stack)
{
    if (stack == NULL) {
        return false;
    }

    stack->items = malloc(INITIAL_CAPACITY * sizeof(*stack->items));

    if (stack->items == NULL) {
        stack->size = 0;
        stack->capacity = 0;
        return false;
    }

    stack->size = 0;
    stack->capacity = INITIAL_CAPACITY;

    return true;
}

//free stack
void parser_stack_free(ParserStack *stack)
{
    if (stack == NULL) {
        return;
    }

    // The stack does not own AST nodes.
    free(stack->items);

    stack->items = NULL;
    stack->size = 0;
    stack->capacity = 0;
}


bool parser_stack_push_terminal(ParserStack *stack, enum token_type token)
{
    if (stack == NULL) {
        return false;
    }

    if (stack->size == stack->capacity) {
        if (!parser_stack_grow(stack)) {
            return false;
        }
    }

    ParserStackItem item = {
        .type = PARSER_STACK_TERMINAL,
        .token = token,
        .node = NULL
    };

    stack->items[stack->size++] = item;

    return true;
}

bool parser_stack_push_node(ParserStack *stack, ASTNode *node)
{
    if (stack == NULL || node == NULL) {
        return false;
    }

    if (stack->size == stack->capacity) {
        if (!parser_stack_grow(stack)) {
            return false;
        }
    }

    ParserStackItem item = {
        .type = PARSER_STACK_NONTERMINAL,
        .token = TOK_EOF,
        .node = node
    };

    stack->items[stack->size++] = item;

    return true;
}

//take the top element out of stack 
bool parser_stack_pop(ParserStack *stack, ParserStackItem *out_item)
{
    if (stack == NULL || out_item == NULL || stack->size == 0) {
        return false;
    }

    *out_item = stack->items[--stack->size];

    return true;
}



bool parser_stack_top(const ParserStack *stack, ParserStackItem *out_item)
{
    if (stack == NULL || out_item == NULL || stack->size == 0) {
        return false;
    }

    *out_item = stack->items[stack->size - 1];

    return true;
}

//checking if parser is empty 
bool parser_stack_is_empty(const ParserStack *stack)
{
    return stack == NULL || stack->size == 0;
}

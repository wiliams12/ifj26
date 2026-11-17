//Marco Suga - xsugama00

#include "parser_stack.h"
#include <stdlib.h>

#ifndef INITIAL_CAPACITY
#define INITIAL_CAPACITY 16
#endif

//double the size of stack to fit more elements
static bool parser_stack_grow(ParserStack *stack)
{
    //AI GENERATED LINE - prompt: Go through my this file and find any logical or syntactic misstakes that can cause problems while running the program (suggestion was rewriting my original stack->capacity * 2 to this)
    size_t new_capacity = stack->capacity == 0 ? INITIAL_CAPACITY : stack->capacity * 2;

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


bool parser_stack_push_terminal(ParserStack *stack, enum token_type token, bool is_unary)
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
        .node = NULL,
        .is_unary = is_unary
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
        .node = node,
        .is_unary = false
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


// nearest terminal from the top; false if there is none
bool parser_stack_top_terminal(const ParserStack *stack, ParserStackItem *out_item) {
    if (stack == NULL || out_item == NULL)
        return false;

    for (size_t i = stack->size; i > 0; i--) {
        if (stack->items[i - 1].type == PARSER_STACK_TERMINAL) {
            *out_item = stack->items[i - 1];
            return true;
        }
    }

    return false;
}

// reads the item at the given depth (0 = top) without removing it
bool parser_stack_peek(const ParserStack *stack, size_t depth, ParserStackItem *out_item) {
    if (stack == NULL || out_item == NULL || depth >= stack->size)
        return false;

    *out_item = stack->items[stack->size - 1 - depth];
    return true;
}


// frees AST nodes still sitting on the stack (use on error paths)
void parser_stack_free_nodes(ParserStack *stack) {
    if (stack == NULL)
        return;

    for (size_t i = 0; i < stack->size; i++) {
        if (stack->items[i].type == PARSER_STACK_NONTERMINAL) {
            ast_free(stack->items[i].node);
            stack->items[i].node = NULL;
        }
    }
}

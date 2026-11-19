//Marco Suga - xsugama00

#include "parser_stack.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define PARSER_STACK_INITIAL_CAPACITY 16


// Grow the array without losing its original pointer on failure
static bool parser_stack_grow(ParserStack *stack)
{
    size_t max_capacity = SIZE_MAX / sizeof(*stack->items);

    if (stack->capacity >= max_capacity)
        return false;

    size_t new_capacity;

    if (stack->capacity == 0) {
        new_capacity = PARSER_STACK_INITIAL_CAPACITY;

        if (new_capacity > max_capacity)
            new_capacity = max_capacity;
    } else if (stack->capacity > max_capacity / 2) {
        new_capacity = max_capacity;
    } else {
        new_capacity = stack->capacity * 2;
    }

    ParserStackItem *new_items =
        realloc(stack->items, new_capacity * sizeof(*new_items));

    if (new_items == NULL)
        return false;

    stack->items = new_items;
    stack->capacity = new_capacity;

    return true;
}

// Append one item. A failed push leaves the stack unchanged
static bool parser_stack_push_item(
    ParserStack *stack,
    ParserStackItem item
)
{
    if (stack == NULL)
        return false;

    if (stack->size == stack->capacity) {
        if (!parser_stack_grow(stack))
            return false;
    }

    stack->items[stack->size++] = item;
    return true;
}

// Initialize a fresh stack
bool parser_stack_init(ParserStack *stack)
{
    if (stack == NULL)
        return false;

    stack->items = NULL;
    stack->size = 0;
    stack->capacity = 0;

    return parser_stack_grow(stack);
}

// Free only the array. AST cleanup is a separate operation
void parser_stack_free(ParserStack *stack)
{
    if (stack == NULL)
        return;

    free(stack->items);

    stack->items = NULL;
    stack->size = 0;
    stack->capacity = 0;
}

// Free subtrees still referenced by active stack items.
void parser_stack_free_nodes(ParserStack *stack)
{
    if (stack == NULL)
        return;

    for (size_t i = 0; i < stack->size; i++) {
        ast_free(stack->items[i].node);
        stack->items[i].node = NULL;
    }
}

// Push a terminal without an AST subtree.
bool parser_stack_push_terminal(
    ParserStack *stack,
    enum token_type token,
    bool is_unary
)
{
    return parser_stack_push_terminal_node(
        stack, token, is_unary, NULL
    );
}

// Push a terminal, optionally carrying a prepared operand subtree.
bool parser_stack_push_terminal_node(
    ParserStack *stack,
    enum token_type token,
    bool is_unary,
    ASTNode *node
)
{
    ParserStackItem item = {
        .type = PARSER_STACK_TERMINAL,
        .token = token,
        .is_unary = is_unary,
        .node = node
    };

    return parser_stack_push_item(stack, item);
}

// Push a nonterminal carrying a subtree.
bool parser_stack_push_node(ParserStack *stack, ASTNode *node)
{
    if (node == NULL)
        return false;

    ParserStackItem item = {
        .type = PARSER_STACK_NONTERMINAL,
        .token = TOK_EOF,
        .is_unary = false,
        .node = node
    };

    return parser_stack_push_item(stack, item);
}

// Remove the top item without freeing its subtree.
bool parser_stack_pop(
    ParserStack *stack,
    ParserStackItem *out_item
)
{
    if (stack == NULL || out_item == NULL || stack->size == 0)
        return false;

    *out_item = stack->items[--stack->size];

    // The removed slot is no longer active.
    stack->items[stack->size].node = NULL;

    return true;
}

// Read the top item without removing it.
bool parser_stack_top(
    const ParserStack *stack,
    ParserStackItem *out_item
)
{
    return parser_stack_peek(stack, 0, out_item);
}

// Read an item by depth: 0 = top, 1 = one below the top.
bool parser_stack_peek(
    const ParserStack *stack,
    size_t depth,
    ParserStackItem *out_item
)
{
    if (stack == NULL || out_item == NULL || depth >= stack->size)
        return false;

    *out_item = stack->items[stack->size - 1 - depth];
    return true;
}

// Find the nearest terminal, skipping nonterminals and markers.
bool parser_stack_top_terminal_index(
    const ParserStack *stack,
    size_t *out_index
)
{
    if (stack == NULL || out_index == NULL)
        return false;

    for (size_t i = stack->size; i > 0; i--) {
        if (stack->items[i - 1].type == PARSER_STACK_TERMINAL) {
            *out_index = i - 1;
            return true;
        }
    }

    return false;
}

// Read the nearest terminal without removing it.
bool parser_stack_top_terminal(
    const ParserStack *stack,
    ParserStackItem *out_item
)
{
    size_t index;

    if (out_item == NULL ||
        !parser_stack_top_terminal_index(stack, &index))
        return false;

    *out_item = stack->items[index];
    return true;
}


//AI-assisted revision (Perplexity)
// prompt: Fix this function so it works with rest of the expression parser the way this stack works (I inserted a hand drawn picture of my stack - in documentation or shown while presenting if I forget to send it to Vilem).


// Insert a marker after the nearest terminal, not necessarily at the top.
bool parser_stack_insert_marker(ParserStack *stack)
{
    size_t terminal_index;

    if (!parser_stack_top_terminal_index(stack, &terminal_index))
        return false;

    if (stack->size == stack->capacity) {
        if (!parser_stack_grow(stack))
            return false;
    }

    size_t insert_index = terminal_index + 1;
    size_t moved_count = stack->size - insert_index;

    if (moved_count != 0) {
        memmove(
            &stack->items[insert_index + 1],
            &stack->items[insert_index],
            moved_count * sizeof(*stack->items)
        );
    }

    stack->items[insert_index] = (ParserStackItem) {
        .type = PARSER_STACK_MARKER,
        .token = TOK_EOF,
        .is_unary = false,
        .node = NULL
    };

    stack->size++;
    return true;
}

// Find the most recently inserted marker still on the stack.
bool parser_stack_last_marker_index(
    const ParserStack *stack,
    size_t *out_index
)
{
    if (stack == NULL || out_index == NULL)
        return false;

    for (size_t i = stack->size; i > 0; i--) {
        if (stack->items[i - 1].type == PARSER_STACK_MARKER) {
            *out_index = i - 1;
            return true;
        }
    }

    return false;
}

// Report whether there are no active items.
bool parser_stack_is_empty(const ParserStack *stack)
{
    return stack == NULL || stack->size == 0;
}
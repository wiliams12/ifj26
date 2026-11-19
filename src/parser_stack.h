//Marco Suga - xsugama00

#ifndef PARSER_STACK_H
#define PARSER_STACK_H

#include <stdbool.h>
#include <stddef.h>

#include "ast.h"
#include "scanner.h"

typedef enum {
    PARSER_STACK_TERMINAL,
    PARSER_STACK_NONTERMINAL,
    PARSER_STACK_MARKER
} ParserStackItemType;

typedef struct {
    ParserStackItemType type;
    enum token_type token;
    bool is_unary;

    // Optional AST subtree associated with this item
    // May also be attached to an operand terminal before its reduction
    ASTNode *node;
} ParserStackItem;

typedef struct {
    ParserStackItem *items;
    size_t size;
    size_t capacity;
} ParserStack;

// Initialize a fresh stack. Do not call again on a live stack
bool parser_stack_init(ParserStack *stack);

// Free only the storage array, not AST nodes
void parser_stack_free(ParserStack *stack);

// Free every AST subtree referenced by an active item and clear its pointer.
// Referenced subtrees must be distinct and must not share ownership
void parser_stack_free_nodes(ParserStack *stack);

// Push a terminal without an AST subtree
bool parser_stack_push_terminal(
    ParserStack *stack,
    enum token_type token,
    bool is_unary
);

// Push a terminal with an optional AST subtree.
// On failure, the caller remains responsible for node
bool parser_stack_push_terminal_node(
    ParserStack *stack,
    enum token_type token,
    bool is_unary,
    ASTNode *node
);

// Push a nonterminal carrying an AST subtree
// On failure, the caller remains responsible for node
bool parser_stack_push_node(ParserStack *stack, ASTNode *node);

// Pop removes the item but does not free its AST subtree
bool parser_stack_pop(ParserStack *stack, ParserStackItem *out_item);

// These operations return copies; they do not transfer AST ownership
bool parser_stack_top(
    const ParserStack *stack,
    ParserStackItem *out_item
);

bool parser_stack_peek(
    const ParserStack *stack,
    size_t depth,
    ParserStackItem *out_item
);

bool parser_stack_top_terminal(
    const ParserStack *stack,
    ParserStackItem *out_item
);

// Indices are counted from the bottom of the array: 0 .. size - 1
bool parser_stack_top_terminal_index(
    const ParserStack *stack,
    size_t *out_index
);

// Insert a handle marker immediately after the nearest terminal
bool parser_stack_insert_marker(ParserStack *stack);

// Find the last handle marker
bool parser_stack_last_marker_index(
    const ParserStack *stack,
    size_t *out_index
);

bool parser_stack_is_empty(const ParserStack *stack);

#endif
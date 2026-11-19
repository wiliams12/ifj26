// Marco Suga - xsugama00

#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include <stddef.h>

#include "var_type.h"
#include "error.h"
#include "scanner.h"

// Types of nodes used in the AST
typedef enum {
    // program structure
    AST_PROGRAM,
    AST_FUNCTION,
    AST_PARAMETER_LIST,
    AST_ARGUMENT_LIST,
    AST_PARAMETER,
    AST_TYPE,
    AST_BLOCK,

    // statements
    AST_VAR_DECL,
    AST_ASSIGNMENT,
    AST_FUNCTION_CALL,
    AST_RETURN,
    AST_IF,
    AST_WHILE,
    AST_FOR,
    AST_EXPRESSION_STATEMENT,

    // Expressions
    AST_BINARY_OP,
    AST_UNARY_OP,
    AST_IDENTIFIER,
    AST_LITERAL,
    AST_MEMBER_ACCESS,

} ASTNodeType;



// Structure representing one node of the AST
typedef struct ASTNode {
    ASTNodeType type;

    // optional textual value owned by this node
    char *value;

    // dynamic array of child nodes
    struct ASTNode **children;
    size_t children_count;
    size_t children_capacity;

    // additional information for specific node types
    bool is_main;
    bool is_mutable;

    //filled in by sematic analysis
    var_type data_type;
    int var_id;

} ASTNode;

// Creates a new AST node
// The value is copied; NULL is allowed
ASTNode *ast_create(ASTNodeType type, const char *value);

// Adds a child to the parent node
// The parent takes ownership of the child on success
ErrorCode ast_add_child(ASTNode *parent, ASTNode *child);

// creates a binary operation node with two children
ASTNode *ast_create_binary(ASTNodeType type, ASTNode *left, ASTNode *right);

// recursively frees the entire AST subtree.

void ast_free(ASTNode *node);

#endif

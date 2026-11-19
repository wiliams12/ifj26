// Marco Suga - xsugama00

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"

// Creates a new AST node.
// value is copied; NULL is allowed.

ASTNode *ast_create(ASTNodeType type, const char *value) {
    ASTNode *node = malloc(sizeof(ASTNode));

    if (node == NULL) {
        return NULL;
    }

    node->type = type;
    node->value = NULL;

    node->children = NULL;
    node->children_count = 0;
    node->children_capacity = 0;

    node->is_main = false;
    node->is_mutable = false;
    
    node->data_type = TYPE_UNKNOWN;
    node->var_id = 0;

    if (value != NULL) {
        size_t value_length = strlen(value);

        node->value = malloc(value_length + 1);

        if (node->value == NULL) {
            free(node);
            return NULL;
        }

        strcpy(node->value, value);
    }

    return node;
}

// adds a child to the parent node.
// parent takes ownership of the child on success.
ErrorCode ast_add_child(ASTNode *parent, ASTNode *child) {
    if (parent == NULL || child == NULL) {
        return ERR_INTERNAL;
    }

    if (parent->children_count == parent->children_capacity) {

        size_t new_capacity;

        if (parent->children_capacity == 0) {
            new_capacity = 4;
        } else {
            if (parent->children_capacity > SIZE_MAX / 2) {
                return ERR_INTERNAL;
            }

            new_capacity = parent->children_capacity * 2;
        }

        // check for multiplication overfloW
        if (new_capacity > SIZE_MAX / sizeof(ASTNode *)) {
            return ERR_INTERNAL;
        }

        ASTNode **new_children =
            realloc(parent->children, new_capacity * sizeof(ASTNode *));

        if (new_children == NULL) {
            return ERR_INTERNAL;
        }

        parent->children = new_children;
        parent->children_capacity = new_capacity;
    }

    parent->children[parent->children_count] = child;
    parent->children_count++;

    return ERR_NONE;
}

// Creates a binary operation node with two children

ASTNode *ast_create_binary(ASTNodeType type, ASTNode *left, ASTNode *right) {
    if (left == NULL || right == NULL)
        return NULL;

    ASTNode *node = ast_create(type, NULL);

    if (node == NULL) {
        return NULL;
    }

    // allocate space for exactly two children
    node->children = malloc(2 * sizeof(ASTNode *));

    if (node->children == NULL) {
        free(node);
        return NULL;
    }

    node->children[0] = left;
    node->children[1] = right;

    node->children_count = 2;
    node->children_capacity = 2;

    return node;
}

// recursively frees the entire AST subtree
void ast_free(ASTNode *node) {
    if (node == NULL) {
        return;
    }

    // Free all child subtrees first
    for (size_t i = 0; i < node->children_count; i++) {
        ast_free(node->children[i]);
    }

    free(node->children);
    free(node->value);
    free(node);
}

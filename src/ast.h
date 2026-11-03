//Marco Suga - xsugama00

#ifndef AST_H
#define AST_H

#include "scanner.h"

// defining structure for AST nodes used in binnary trees 
typedef struct ASTNode{
    enum token_type type;
    char *value;
    struct ASTNode *left;
    struct ASTNode *right;
}ASTNode;

//declaring functions to be used in ast.c 
ASTNode *ast_create(enum token_type, const char *value);
ASTNode *ast_create_binary(enum token_type, ASTNode *left, ASTNode *right);
void ast_free(ASTNode *node);

#endif
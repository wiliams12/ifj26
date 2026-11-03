//Marco Suga - xsugama00

#include <stdlib.h>
#include <string.h>
#include "ast.h"

//this function assigns value to singular node
ASTNode *ast_create(enum token_type type, const char *value){
    ASTNode *node = malloc(sizeof(ASTNode));

    if(!node){
        return NULL;
    }

    node->type = type;


    if(value != NULL){
        node->value = malloc(sizeof(char)*strlen(value) + 1);
        if(!node->value){
            free(node);
            return NULL;
        }
        strcpy(node->value, value);
    }else{
        node->value = NULL;
    }


    node->left = NULL;
    node->right = NULL;

    return node;
}

//add proper branching to node
ASTNode *ast_create_binary(enum token_type type, ASTNode *left, ASTNode *right){
    ASTNode *node = ast_create(type, NULL);
    if(!node){
        return NULL;
    }
    node->left = left;
    node->right = right;
    return node;
}

//free function for the whole tree
void ast_free(ASTNode *node){
    if(node == NULL) return;
    
    ast_free(node->left);        
    ast_free(node->right);        

    free(node->value);
    free(node);
}

//TODO: pridať viac detí na jednom node než 2 
//Hana Vymazalova xvymazh00

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
 
#include "ast.h"
#include "error.h"
#include "semantic.h"
#include "symtable.h"



// TODO move the main check from parser here
static void check_main (ASTNode *tree){
    int main_count = 0;
    data_func_t *main_func = NULL;

    for (ASTnode *node = tree; node != NULL; node = node->right){
        if(node->type == TOK_KW_DEF && has_main_symbol){
            main_count ++;

        }
    }

    if (main_count == 0) error_exit("missin @main function", 3, -1);
    if (main_count > 1) error_exit("more than 1 @main function", 4, -1);
    if (main_func == NULL) error_exit("internal error: @main not in func table", 99, -1);
    if (main_func->param_num != 0) error_exit("@main cannot have parameters", 5, -1);
    if (main_func->return_type != TYPE_UNIT) error_exit("@main must return UNIT", 6, -1);

}

//1. function collection

static var_type convert_type(const char *name) {
    if (name == NULL) return TYPE_UNKNOWN;
    if (strcmp(name, "Int") == 0)    return TYPE_INT;
    if (strcmp(name, "Double") == 0) return TYPE_DOUBLE;
    if (strcmp(name, "String") == 0) return TYPE_STRING;
    if (strcmp(name, "Unit") == 0)   return TYPE_UNIT;
    if (strcmp(name, "Boolean") == 0) return TYPE_BOOL;
    return TYPE_UNKNOWN;
}

static ErrorCode collect_functions  (ASTNode *program){

    for (size_t i = 0; i < program->children_count; i++){
        ASTNode *function = program->children[i];
        ASTNode *parameter_list = function->children[0];
        ASTNode *function_type = function->children [1];

        var_type return_type = convert_type(function_type->value);
        data_func_t *data = create_function(return_type);
        data->return_given = (function_type->value != NULL); //to differentiate not written and unknown
        data->node = function;
        data->is_main = function->is_main;
        data->is_defined = true;

        param_group_t *param_group = add_param_group(data);

        for (size_t j = 0; j < parameter_list->children_count; j++){
            ASTNode *param = parameter_list->children[j];
            ASTNode *param_type = param->children[0];

            add_param_to_group (param_group, param->value, convert_type(param_type->value));
        }
    
        symtab = insert_func (symtab, function->value, data);
    }
    return ERR_NONE;
}


// TODO:
// add return_given to data_func_t for convert_type
// add error chcking for functions
// add PASS 2 -> checking each function block
//Hana Vymazalova xvymazh00

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
 
#include "ast.h"
#include "error.h"
#include "semantic.h"
#include "symtable.h"
#include "ast.h"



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
    if (name == NULL) error_exit("Missing parameter type", ERR_TYPE, __LINE__);
    if (strcmp(name, "Int") == 0)    return TYPE_INT;
    if (strcmp(name, "Double") == 0) return TYPE_DOUBLE;
    if (strcmp(name, "String") == 0) return TYPE_STRING;
    if (strcmp(name, "Unit") == 0)   return TYPE_UNIT;
    if (strcmp(name, "Boolean") == 0) return TYPE_BOOL;
    error_exit("Invalid parameter type", ERR_TYPE, __LINE__);
}

static ErrorCode collect_functions  (ASTNode *program){

    if (program == NULL ||  program->type != AST_PROGRAM )  {
        error_exit("Program node error", ERR_OTHER, __LINE__);
    }
    for (size_t i = 0; i < program->children_count; i++){

        ASTNode *function = program->children[i];
        ASTNode *function_type = NULL;
        size_t child_index = 0;

        if (function == NULL || function->children == NULL || function->type != AST_FUNCTION || function->children_count < 2 )  {
            error_exit("Function node error", ERR_OTHER, __LINE__);
        }

        if (symtab_search(symtab, function->value) != NULL) {
            error_exit("Function name redefined", ERR_REDEFINED, __LINE__);
        }

        //initializating an empty function
        data_func_t *data = NULL;
        data = create_function(TYPE_UNKNOWN); //TODO add type unknown to var_type in symtable.h
        
        data->node = function;
        data->is_main = function->is_main;
        data->is_defined = true;

        //go through every parameter_list of a function == PARAMLISTS extension 
        while (child_index < function->children_count && function->children[child_index]->type == AST_PARAMETER_LIST){
            
            ASTNode *param_list = function->children[child_index];
            param_group_t *param_group = add_param_group(data);

            //checking every parameter in each param group / param list node
            for (size_t p = 0; p < param_list->children_count; p++){
                
                ASTNode *param = param_list->children[p];
                if (param == NULL || param->type != AST_PARAMETER || param->children_count != 1){
                    error_exit ("Paramter node error", ERR_OTHER, __LINE__);
                }

                ASTNode *param_type = param->children[0];
                if (param_type == NULL || param_type->type != AST_TYPE){
                    error_exit ("Invalid paramter type", ERR_OTHER, __LINE__);
                }
                
                //check duplicates / redefinitions
                //loop for every parameter list to the current one
                for (size_t l = 0; l <= child_index; l++){

                    ASTNode *previous_group = function->children[l];
                    if (previous_group == NULL) {
                        error_exit("Invalid parameter group", ERR_OTHER, __LINE__);
                    }

                    //loop for every parameter in current group
                    for (size_t k = 0; k < previous_group->children_count; k++){
                        if (l==child_index && k>=p) break; //dont compare against parameters after the current one
                

                        ASTNode *previous_param = previous_group->children[k];
                        if (param->value == NULL|| previous_param->value == NULL) {
                            error_exit("Paramater names not defined", ERR_UNDEFINED, __LINE__);
                        }
                        if (strcmp(param->value, previous_param->value) == 0){
                            error_exit("Redefined parameter name", ERR_REDEFINED, __LINE__);
                        }
                    }
                }

            add_param_to_group (param_group, param->value, convert_type(param_type->value));
            }

        child_index++;
        }

    //the next child node must be return type
    if (child_index +2 != function->children_count || function->children[child_index]->type != AST_TYPE){
        error_exit("Invalid function return type node", ERR_OTHER, __LINE__);
    }

    function_type = function->children[child_index];
    data->return_type = convert_type(function_type->value);

    child_index++;

    //the final child node must be block / the function body
    if (child_index +1 != function->children_count || function->children[child_index]->type != AST_BLOCK){
        error_exit("Invalid function block node", ERR_OTHER, __LINE__);
    }
    
    //add the checked function and its data to the symtable
    symtab = insert_func(symtab, function->value, data);
    }

    return ERR_NONE;
}


// TODO:
// add type unknown to var_type in symtable.h
// add PASS 2 -> checking each function block
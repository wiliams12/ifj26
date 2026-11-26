// Hana Vymazalova xvymazh00

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "semantic.h"
#include "symtable.h"

//*****************/
// declarations //
//*****************/

static symtab_t symtab = NULL;
static scope_stack_t scope_stack;
static data_func_t *current_function = NULL;

// function collection
static var_type convert_type(const char *name);
static ErrorCode collect_functions(ASTNode *program);

// block and statement checking
static ErrorCode block_check(ASTNode *block);
static ErrorCode statement_check(ASTNode *statement);
static ErrorCode return_check(ASTNode *return_node);
static ErrorCode cycle_check(ASTNode *control_node);

// function checking
static ErrorCode function_check(ASTNode *called_function);
static ErrorCode builtin_function_check(ASTNode *called_function);
static ErrorCode check_builtin_argument(ASTNode *arguments, size_t index,
                                        var_type expected_type);

// expression checking
static ErrorCode expression_check(ASTNode *expression);
static ErrorCode get_expression_type(ASTNode *expression, var_type *result_type);

typedef struct {
    var_type type;
    bool returns;
} block_result_t;

// return type block checking
static block_result_t block_result(ASTNode *block);
static block_result_t statement_result(ASTNode *statement);
static block_result_t combine_branches(block_result_t a, block_result_t b);


// helper functions
static var_type convert_type(const char *name) {
    if (name == NULL)
        return TYPE_UNKNOWN;
    if (strcmp(name, "Int") == 0)
        return TYPE_INT;
    if (strcmp(name, "Double") == 0)
        return TYPE_DOUBLE;
    if (strcmp(name, "String") == 0)
        return TYPE_STRING;
    if (strcmp(name, "Unit") == 0)
        return TYPE_UNIT;
    if (strcmp(name, "Boolean") == 0)
        return TYPE_BOOL;
    error_exit("Invalid parameter type", ERR_TYPE, __LINE__);
    return TYPE_UNKNOWN;
}

static bool type_fits(var_type expected, var_type actual) {
    if (expected == TYPE_ANY)
        return true;
    if (expected == actual)
        return true;
    return expected == TYPE_DOUBLE && actual == TYPE_INT;
}

//made by claude, differenciate between string, bool, int and double literal
static var_type literal_type(const char *value) {
    if (strcmp(value, "true") == 0 || strcmp(value, "false") == 0)
        return TYPE_BOOL;

    bool only_digits = (value[0] != '\0');
    bool looks_numeric =
        (value[0] >= '0' && value[0] <= '9') || value[0] == '.';
    for (const char *c = value; *c != '\0'; c++) {
        if ((*c < '0' || *c > '9') && *c != '_')
            only_digits = false;
        if (strchr("0123456789_.eE+-dD", *c) == NULL)
            looks_numeric = false;
    }

    if (only_digits)
        return TYPE_INT;
    if (looks_numeric)
        return TYPE_DOUBLE;
    return TYPE_STRING;
}

static block_result_t statement_result(ASTNode *statement) {
    block_result_t result = {TYPE_UNIT, false};

    switch (statement->type) {

    case AST_RETURN:
        result.returns = true;
        break;

    case AST_EXPRESSION_STATEMENT:
        result.type = statement->data_type;
        break;

    case AST_FUNCTION_CALL:
        get_expression_type(statement, &result.type);
        break;

    case AST_IF: {
        block_result_t then_result =
            block_result(statement->children[1]);
        statement->children[1]->data_type = then_result.type;

        block_result_t else_result = {TYPE_UNIT, false};

        if (statement->children_count == 3) {
            ASTNode *else_branch = statement->children[2];

            if (else_branch->type == AST_IF) {
                else_result = statement_result(else_branch);
            } else {
                else_result = block_result(else_branch);
            }
            else_branch->data_type = else_result.type;
        }

        result = combine_branches(then_result, else_result);
        statement->data_type = result.type;
        break;
    }

    default:
        result.type = TYPE_UNIT;
        result.returns = false;
        break;
    }

    return result;
}

static block_result_t block_result(ASTNode *block) {
    block_result_t result = {TYPE_UNIT, false};

    if (block == NULL || block->children_count == 0) {
        return result;
    }

    ASTNode *last_statement =
        block->children[block->children_count - 1];

    return statement_result(last_statement);
}

static block_result_t combine_branches(block_result_t a, block_result_t b) {
    block_result_t result = {TYPE_UNKNOWN, false};

    if (a.returns && b.returns) {
        result.returns = true;
        return result;
    }

    if (a.returns) {
        return b;
    }

    if (b.returns) {
        return a;
    }

    if (a.type == b.type) {
        result.type = a.type;
    }
    else if ((a.type == TYPE_INT || a.type == TYPE_DOUBLE) && (b.type == TYPE_INT || b.type == TYPE_DOUBLE)) {
        result.type = TYPE_DOUBLE;
    }

    return result;
}


//***************************/
// 1. function collection //
//***************************/


static ErrorCode collect_functions(ASTNode *program) {

    if (program == NULL || program->type != AST_PROGRAM) {
        error_exit("Program node error", ERR_INTERNAL, __LINE__);
    }
    for (size_t i = 0; i < program->children_count; i++) {

        ASTNode *function = program->children[i];
        ASTNode *function_type = NULL;
        size_t child_index = 0;

        if (function == NULL || function->children == NULL ||
            function->type != AST_FUNCTION || function->children_count < 2 ||
            function->value == NULL) {
            error_exit("Function node error", ERR_OTHER, __LINE__);
        }

        if (symtab_search(symtab, function->value) != NULL) {
            error_exit("Function name redefined", ERR_REDEFINED, __LINE__);
        }

        // initializating an empty function
        data_func_t *data = NULL;
        data = create_function(TYPE_UNKNOWN);

        if (data == NULL) {
            error_exit("Function allocation failed", ERR_OTHER, __LINE__);
        }

        data->node = function;
        data->is_main = function->is_main;
        data->is_defined = true;

        // go through every parameter_list of a function == PARAMLISTS extension
        while (child_index < function->children_count &&
               function->children[child_index] != NULL &&
               function->children[child_index]->type == AST_PARAMETER_LIST) {

            ASTNode *param_list = function->children[child_index];
            param_group_t *param_group = add_param_group(data);

            if (param_group == NULL) {
                error_exit("Parameter group allocation failed", ERR_OTHER,
                           __LINE__);
            }

            // checking every parameter in each param group / param list node
            for (size_t p = 0; p < param_list->children_count; p++) {

                ASTNode *param = param_list->children[p];
                if (param == NULL || param->type != AST_PARAMETER ||
                    param->children_count != 1) {
                    error_exit("Paramter node error", ERR_OTHER, __LINE__);
                }

                ASTNode *param_type = param->children[0];
                if (param_type == NULL || param_type->type != AST_TYPE) {
                    error_exit("Invalid paramter type", ERR_OTHER, __LINE__);
                }

                // check duplicates / redefinitions
                // loop for every parameter list to the current one
                for (size_t l = 0; l <= child_index; l++) {

                    ASTNode *previous_group = function->children[l];
                    if (previous_group == NULL) {
                        error_exit("Invalid parameter group", ERR_OTHER, __LINE__);
                    }

                    // loop for every parameter in current group
                    for (size_t k = 0; k < previous_group->children_count;
                         k++) {
                        if (l == child_index && k >= p)
                            break; // dont compare against parameters after the current one

                        ASTNode *previous_param = previous_group->children[k];
                        if (previous_param == NULL || param->value == NULL ||
                            previous_param->value == NULL) {
                            error_exit("Paramater names not defined", ERR_INTERNAL, __LINE__);
                        }
                        if (strcmp(param->value, previous_param->value) == 0) {
                            error_exit("Redefined parameter name", ERR_REDEFINED, __LINE__);
                        }
                    }
                }

                var_type parameter_type = convert_type(param_type->value);
                if (parameter_type == TYPE_UNKNOWN) {
                    error_exit("Missing parameter type", ERR_INTERNAL, __LINE__);
                }

                param->data_type = parameter_type;
                add_param_to_group(param_group, param->value, convert_type(param_type->value));
            }

            child_index++;
        }

        // the next child node must be return type
        if (child_index + 2 != function->children_count ||
            function->children[child_index]->type != AST_TYPE) {
            error_exit("Invalid function return type node", ERR_OTHER, __LINE__);
        }

        function_type = function->children[child_index];
        data->return_type = convert_type(function_type->value);
        function->data_type = data->return_type;

        // check main
        if (data->is_main) {
            int main_parameters = 0;
            for (param_group_t *g = data->param_groups; g != NULL; g = g->next) {
                main_parameters += g->param_num;
            }

            if (main_parameters != 0) {
                error_exit("@main must not have parameters", ERR_ARGUMENTS, __LINE__);
            }

            if (data->return_type != TYPE_UNKNOWN &&
                data->return_type != TYPE_UNIT) {
                error_exit("@main must return Unit", ERR_TYPE, __LINE__);
            }
        }

        child_index++;

        // the final child node must be block / the function body
        if (child_index + 1 != function->children_count ||
            function->children[child_index]->type != AST_BLOCK) {
            error_exit("Invalid function block node", ERR_OTHER, __LINE__);
        }

        // add the checked function and its data to the symtable
        symtab = insert_func(symtab, function->value, data);
    }
    return ERR_NONE;

}

//***********************/
// 2. block checking //
//***********************/


static ErrorCode block_check(ASTNode *block) {

    if (block == NULL || block->type != AST_BLOCK) {
        error_exit("Block node error", ERR_OTHER, __LINE__);
    }

    // each block has its own scope, block checks are called for functions, if, while and for cycles
    scope_stack_push(&scope_stack, NULL);

    for (size_t i = 0; i < block->children_count; i++) {
        ASTNode *statement = block->children[i];

        if (statement == NULL) {
            error_exit("Null statement in block", ERR_OTHER, __LINE__);
        }

        switch (statement->type) {
        case AST_FUNCTION_CALL:
            function_check(statement);
            break;

        case AST_RETURN:
            return_check(statement);
            break;

        case AST_VAR_DECL:
        case AST_ASSIGNMENT:
        case AST_EXPRESSION_STATEMENT:
            statement_check(statement);
            break;

        case AST_IF:
        case AST_WHILE:
        case AST_FOR:
            cycle_check(statement);
            break;

        default:
            error_exit("Unexpected statement in block", ERR_OTHER, __LINE__);
        }
    }
    scope_stack_pop(&scope_stack);
    return ERR_NONE;
}

// function check

static ErrorCode function_check(ASTNode *called_function) {
    if (called_function == NULL || called_function->type != AST_FUNCTION_CALL) {
        error_exit("Invalid function call", ERR_OTHER, __LINE__);
    }

    node_t *function_node = symtab_search(symtab, called_function->value);

    // does the function exist
    if (function_node == NULL) {
        error_exit("Function doesn't exist", ERR_UNDEFINED, __LINE__);
    }

    if (function_node->type != FUNCTION) {
        error_exit("Symbol is not a function", ERR_UNDEFINED, __LINE__);
    }

    data_func_t *function_node_data = (data_func_t *)function_node->data;

    // is it builtin?
    if (function_node_data->is_builtin) {
        return builtin_function_check(called_function);
    }

    // is function defined
    if (!function_node_data->is_defined) {
        error_exit("Function is undefined", ERR_UNDEFINED, __LINE__);
    }

    // correct number of arguments lists compared to paramters lists
    if ((int)called_function->children_count !=
        function_node_data->param_groups_num) { //(int) bc we are comapring int and ize_t = converted negative int could become a huge number
        error_exit("Incorrect number of parameters lists", ERR_ARGUMENTS, __LINE__);
    }

    // corect type of arguments in each argument list
    param_group_t *group = function_node_data->param_groups;

    for (size_t a = 0; a < called_function->children_count;
         a++, group = group->next) { // go through arg lists
        ASTNode *argument_list = called_function->children[a];

        if (argument_list == NULL || argument_list->type != AST_ARGUMENT_LIST) {
            error_exit("Invalid argument list", ERR_OTHER, __LINE__);
        }

        // check the number of arguments in this list
        if ((int)argument_list->children_count != group->param_num) {
            error_exit("Incorrect number of arguments in group", ERR_ARGUMENTS,
                       __LINE__);
        }

        // check each argument
        param_t *parameter = group->params;

        for (size_t p = 0; p < argument_list->children_count; p++, parameter = parameter->next) {
            ASTNode *argument = argument_list->children[p];

            expression_check(argument); // is the argument defined? in a correct scope?
            var_type argument_type;
            get_expression_type(argument, &argument_type); // what does it return?

            if (!type_fits(parameter->type, argument_type)) {
                error_exit("Incorrect argument type", ERR_ARGUMENTS, __LINE__);
            }
        }
    }
    return ERR_NONE;
}

// created by claude, go through every function body and check
static ErrorCode function_body_check(ASTNode *function) {
    if (function == NULL || function->children_count < 2) {
        error_exit("Invalid function node", ERR_INTERNAL, __LINE__);
    }

    node_t *function_node = symtab_search(symtab, function->value);
    data_func_t *data = (data_func_t *)function_node->data;
    current_function = data;

    scope_stack_push(&scope_stack, NULL);

    for (param_group_t *g = data->param_groups; g != NULL; g = g->next) {
        for (param_t *p = g->params; p != NULL; p = p->next) {
            data_var_t *variable = create_variable(p->type, false, true); // parameters are not modifiable
            scope_stack.top->table = insert_var(scope_stack.top->table, p->name, variable);
        }
    }

    ASTNode *body = function->children[function->children_count - 1];
    block_check(body);

    block_result_t result = block_result(body);

    // check return type
    if (data->return_type == TYPE_UNKNOWN) {

        // function without explicit type
        if (result.type == TYPE_UNKNOWN) {
            error_exit("Cannot infer return type", ERR_TYPE, __LINE__);
        }

        data->return_type = result.type;
    }
    else if (data->return_type != TYPE_UNIT && !result.returns) {

        // explicit return type must match the resulting return type of a function body
        if (result.type == TYPE_UNKNOWN ||
            !type_fits(data->return_type, result.type)) {
            error_exit("Function body does not match return type", ERR_TYPE, __LINE__);
        }
    }

    function->data_type = data->return_type;
    body->data_type = result.type;

    // @main must return unit
    if (data->is_main && data->return_type != TYPE_UNIT) {
        error_exit("@main must return Unit", ERR_TYPE, __LINE__);
    }

    scope_stack_pop(&scope_stack);

    return ERR_NONE;
}

static ErrorCode builtin_function_check(ASTNode *called_function) {
    if (called_function->children_count != 1) {
        error_exit("Invalid number of argument groups inside built in function", ERR_ARGUMENTS, __LINE__);
    }

    ASTNode *arguments = called_function->children[0];
    size_t count = arguments->children_count;

    if (strcmp(called_function->value, "print") == 0 ||
        strcmp(called_function->value, "toStr") == 0) {

        if (count != 1) {
            error_exit("Invalid number of arguments", ERR_ARGUMENTS, __LINE__);
        }

        // any type is accepted
        expression_check(arguments->children[0]);
        var_type argument_type;
        get_expression_type(arguments->children[0], &argument_type);
    }

    else if (strcmp(called_function->value, "readLine") == 0 ||
             strcmp(called_function->value, "readInt") == 0 ||
             strcmp(called_function->value, "readDouble") == 0 ||
             strcmp(called_function->value, "readBoolean") == 0) {

        if (count != 0) {
            error_exit("Invalid number of arguments", ERR_ARGUMENTS, __LINE__);
        }
    }

    else if (strcmp(called_function->value, "toInt") == 0) {
        if (count != 1) {
            error_exit("Invalid number of arguments", ERR_ARGUMENTS, __LINE__);
        }
        check_builtin_argument(arguments, 0, TYPE_DOUBLE);
    }

    else if (strcmp(called_function->value, "strLength") == 0) {
        if (count != 1) {
            error_exit("Invalid number of arguments", ERR_ARGUMENTS, __LINE__);
        }
        check_builtin_argument(arguments, 0, TYPE_STRING);
    }

    else if (strcmp(called_function->value, "subStr") == 0) {
        if (count != 3) {
            error_exit("Invalid number of arguments", ERR_ARGUMENTS, __LINE__);
        }
        check_builtin_argument(arguments, 0, TYPE_STRING);
        check_builtin_argument(arguments, 1, TYPE_INT);
        check_builtin_argument(arguments, 2, TYPE_INT);
    }

    else if (strcmp(called_function->value, "ord") == 0) {
        if (count != 2) {
            error_exit("Invalid number of arguments", ERR_ARGUMENTS, __LINE__);
        }
        check_builtin_argument(arguments, 0, TYPE_STRING);
        check_builtin_argument(arguments, 1, TYPE_INT);
    }

    else if (strcmp(called_function->value, "chr") == 0) {
        if (count != 1) {
            error_exit("Invalid number of arguments", ERR_ARGUMENTS, __LINE__);
        }
        check_builtin_argument(arguments, 0, TYPE_INT);
    }

    else {
        error_exit("Unknown built-in function", ERR_UNDEFINED, __LINE__);
    }

    return ERR_NONE;
}

static ErrorCode check_builtin_argument(ASTNode *arguments, size_t index, var_type expected_type) {
    if (arguments == NULL || index >= arguments->children_count || arguments->children[index] == NULL) {
        error_exit("Invalid built-in argument", ERR_ARGUMENTS, __LINE__);
    }

    var_type actual_type;
    ASTNode *argument = arguments->children[index];

    expression_check(argument);
    get_expression_type(argument, &actual_type);

    // int must allow double
    if (!type_fits(expected_type, actual_type)) {
        error_exit("Incorrect built-in argument type", ERR_ARGUMENTS, __LINE__);
    }

    return ERR_NONE;
}

// return check

static ErrorCode return_check(ASTNode *return_node) {

    if (return_node == NULL || return_node->type != AST_RETURN ||
        return_node->children_count > 1) {
        error_exit("Invalid return statement", ERR_OTHER, __LINE__);
    }

    if (current_function == NULL) {
        error_exit("Return outside of a function", ERR_INTERNAL, __LINE__);
    }

    if (current_function->return_type == TYPE_UNKNOWN) {
        error_exit("Return requires an explicit return type", ERR_TYPE,  __LINE__);
    }

    // empty return
    if (return_node->children_count == 0) {
        if (current_function->return_type != TYPE_UNIT) {
            error_exit("Missing return expression", ERR_TYPE, __LINE__);
        }

        return ERR_NONE;
    }

    // return with an expression
    ASTNode *expression = return_node->children[0];

    expression_check(expression);

    var_type actual_type;
    get_expression_type(expression, &actual_type);

    if (current_function->return_type == TYPE_UNIT) {
        return ERR_NONE;
    }

    if (!type_fits(current_function->return_type, actual_type)) {
        error_exit("Incorrect return type", ERR_TYPE, __LINE__);
    }

    return ERR_NONE;
}

// expression check

static ErrorCode expression_check(ASTNode *expression) {
    if (expression == NULL) {
        error_exit("Missing expression", ERR_OTHER, __LINE__);
    }

    switch (expression->type) {

    case AST_LITERAL:
        break;

    case AST_IDENTIFIER: {
        if (expression->value == NULL) {
            error_exit("Invalid identifier", ERR_OTHER, __LINE__);
        }

        node_t *variable = scope_stack_search(&scope_stack, expression->value);

        // even if the variable is NULL, it could be a function call without function parameters
        if (variable == NULL) {
            node_t *function_node = symtab_search(symtab, expression->value);

            if (function_node != NULL && function_node->type == FUNCTION) {
                data_func_t *function_data = (data_func_t *)function_node->data;

                // a function that HAS parameter lists (even an empty one) must be called with them
                if (function_data->param_groups_num != 0) {
                    error_exit("Function used without its argument lists", ERR_ARGUMENTS, __LINE__);
                }

                break;
            }
        }

        if (variable == NULL) {
            error_exit("Undefined variable", ERR_UNDEFINED, __LINE__);
        }

        if (variable->type != VARIABLE) {
            error_exit("Identifier is not a variable", ERR_UNDEFINED, __LINE__);
        }

        data_var_t *variable_data = (data_var_t *)variable->data;

        if (variable_data == NULL) {
            error_exit("Invalid variable data", ERR_INTERNAL, __LINE__);
        }

        if (!variable_data->is_init) {
            error_exit("Variable is not initialized", ERR_UNDEFINED, __LINE__);
        }

        break;
    }

    case AST_BINARY_OP:
        if (expression->children_count != 2) {
            error_exit("Invalid binary operation", ERR_OTHER, __LINE__);
        }

        expression_check(expression->children[0]);
        expression_check(expression->children[1]);
        break;

    case AST_UNARY_OP:
        if (expression->children_count != 1) {
            error_exit("Invalid unary operation", ERR_OTHER, __LINE__);
        }

        expression_check(expression->children[0]);
        break;

    case AST_FUNCTION_CALL:
        function_check(expression);
        break;

    // valmem extention
    case AST_MEMBER_ACCESS:
        if (expression->children_count != 1) {
            error_exit("Invalid member access", ERR_INTERNAL, __LINE__);
        }

        expression_check(expression->children[0]);
        break;

    case AST_IF:
        if (expression->children_count < 2 || expression->children_count > 3 ||
            expression->children[0] == NULL || expression->children[1] == NULL) {
            error_exit("Invalid if expression", ERR_INTERNAL, __LINE__);
        }

        expression_check(expression->children[0]);
        block_check(expression->children[1]);

        if (expression->children_count == 3) {
            if (expression->children[2] == NULL) {
                error_exit("Invalid else branch", ERR_INTERNAL, __LINE__);
            }
            if (expression->children[2]->type == AST_IF) {
                expression_check(expression->children[2]);
            } else {
                block_check(expression->children[2]);
            }
        }
        break;

    default:
        error_exit("Invalid expression node", ERR_INTERNAL, __LINE__);
    }

    return ERR_NONE;
}

static ErrorCode get_expression_type(ASTNode *expression, var_type *result_type) {
    if (expression == NULL || result_type == NULL) {
        error_exit("Invalid expression type request", ERR_INTERNAL, __LINE__);
    }

    *result_type = TYPE_UNKNOWN;

    switch (expression->type) {

    case AST_LITERAL: {
        if (expression->value == NULL) {
            *result_type = TYPE_UNIT;
        } else {
            *result_type = literal_type(expression->value);
        }
    }

    break;

    case AST_IDENTIFIER: {
        if (expression->value == NULL) {
            error_exit("Invalid identifier", ERR_INTERNAL, __LINE__);
        }

        node_t *variable_node = scope_stack_search(&scope_stack, expression->value);

        // a function without param list called by its bare name
        if (variable_node == NULL) {
            node_t *function_node = symtab_search(symtab, expression->value);

            if (function_node != NULL && function_node->type == FUNCTION) {
                *result_type = ((data_func_t *)function_node->data)->return_type;
                break;
            }
        }

        if (variable_node == NULL || variable_node->type != VARIABLE) {
            error_exit("Undefined variable", ERR_UNDEFINED, __LINE__);
        }

        data_var_t *variable_data = (data_var_t *)variable_node->data;

        if (variable_data == NULL) {
            error_exit("Invalid variable data", ERR_INTERNAL, __LINE__);
        }

        *result_type = variable_data->type;
    }

    break;

    case AST_FUNCTION_CALL: {

        if (expression->value == NULL) {
            error_exit("Invalid function call", ERR_INTERNAL, __LINE__);
        }

        node_t *function_node = symtab_search(symtab, expression->value);

        if (function_node == NULL || function_node->type != FUNCTION) {
            error_exit("Undefined function", ERR_UNDEFINED, __LINE__);
        }

        data_func_t *function_data = (data_func_t *)function_node->data;

        if (function_data == NULL) {
            error_exit("Invalid function data", ERR_INTERNAL, __LINE__);
        }

        *result_type = function_data->return_type;
    }

    break;

    case AST_UNARY_OP: {
        if (expression->children_count != 1 ||
            expression->children[0] == NULL || expression->value == NULL) {
            error_exit("Invalid unary operation", ERR_INTERNAL, __LINE__);
        }

        var_type operand_type;

        get_expression_type(expression->children[0], &operand_type);

        if (strcmp(expression->value, "!") == 0) {
            if (operand_type != TYPE_BOOL) {
                error_exit("Logical NOT (!) requires Boolean operand", ERR_TYPE, __LINE__);
            }

            *result_type = TYPE_BOOL;
        }

        else if (strcmp(expression->value, "+") == 0 ||
                 strcmp(expression->value, "-") == 0) {

            if (operand_type != TYPE_INT && operand_type != TYPE_DOUBLE) {
                error_exit("Unary arithmetic requires numeric operand", ERR_TYPE, __LINE__);
            }

            *result_type = operand_type;
        } else {
            error_exit("Unknown unary operator", ERR_INTERNAL, __LINE__);
        }

        break;
    }

    case AST_BINARY_OP: {
        if (expression->children_count != 2 ||
            expression->children[0] == NULL ||
            expression->children[1] == NULL || expression->value == NULL) {
            error_exit("Invalid binary operation", ERR_INTERNAL, __LINE__);
        }

        var_type left_type;
        var_type right_type;

        get_expression_type(expression->children[0], &left_type);
        get_expression_type(expression->children[1], &right_type);

        const char *op = expression->value;

        // addition
        if (strcmp(op, "+") == 0) {

            // string
            if (left_type == TYPE_STRING && right_type == TYPE_STRING) {
                *result_type = TYPE_STRING;
            }

            // numeric
            else if ((left_type == TYPE_INT || left_type == TYPE_DOUBLE) &&
                     (right_type == TYPE_INT || right_type == TYPE_DOUBLE)) {

                *result_type =
                    (left_type == TYPE_DOUBLE || right_type == TYPE_DOUBLE) ? TYPE_DOUBLE : TYPE_INT;
            } else {
                error_exit("Incompatible operands for addition", ERR_TYPE, __LINE__);
            }
        }

        // substraction, multiplication, devision
        else if (strcmp(op, "-") == 0 || strcmp(op, "*") == 0 ||
                 strcmp(op, "/") == 0) {
            if ((left_type == TYPE_INT || left_type == TYPE_DOUBLE) &&
                (right_type == TYPE_INT || right_type == TYPE_DOUBLE)) {

                *result_type = ((left_type == TYPE_DOUBLE || right_type == TYPE_DOUBLE) ? TYPE_DOUBLE : TYPE_INT);
            } else {
                error_exit("Substraction, multiplication and devision requires numeric opperands", ERR_TYPE, __LINE__);
            }
        }

        // relations
        else if (strcmp(op, "<") == 0 || strcmp(op, ">") == 0 ||
                 strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0) {

            bool both_numeric =
                (left_type == TYPE_INT || left_type == TYPE_DOUBLE) &&
                (right_type == TYPE_INT || right_type == TYPE_DOUBLE);

            bool both_strings =
                left_type == TYPE_STRING && right_type == TYPE_STRING;

            if (!both_numeric && !both_strings) {
                error_exit("Incompatible operands for comparison", ERR_TYPE, __LINE__);
            }

            *result_type = TYPE_BOOL;
        }

        // equality
        else if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {

            bool both_numeric =
                (left_type == TYPE_INT || left_type == TYPE_DOUBLE) &&
                (right_type == TYPE_INT || right_type == TYPE_DOUBLE);

            if (left_type != right_type && !both_numeric) {
                error_exit("Incompatible operands for equality", ERR_TYPE, __LINE__);
            }

            *result_type = TYPE_BOOL;
        }

        // logical (boolthen)
        else if (strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {

            if (left_type != TYPE_BOOL || right_type != TYPE_BOOL) {
                error_exit("Logical operators require Boolean operands", ERR_TYPE, __LINE__);
            }

            *result_type = TYPE_BOOL;
        }

        else {
            error_exit("Unknown binary operator", ERR_INTERNAL, __LINE__);
        }

        break;
    }

    // valmem
    case AST_MEMBER_ACCESS: {
        if (expression->children_count != 1 ||
            expression->children[0] == NULL || expression->value == NULL) {
            error_exit("Invalid member access", ERR_INTERNAL, __LINE__);
        }

        var_type receiver_type;
        get_expression_type(expression->children[0], &receiver_type);

        if (strcmp(expression->value, "toString") == 0) {
            *result_type = TYPE_STRING;
        }

        else if (strcmp(expression->value, "toInt") == 0) {
            if (receiver_type != TYPE_DOUBLE) {
                error_exit("toInt requires Double receiver", ERR_TYPE, __LINE__);
            }

            *result_type = TYPE_INT;
        }

        else if (strcmp(expression->value, "floor") == 0) {
            if (receiver_type != TYPE_DOUBLE) {
                error_exit("floor requires Double receiver", ERR_TYPE, __LINE__);
            }

            *result_type = TYPE_DOUBLE;
        }

        else if (strcmp(expression->value, "length") == 0) {
            if (receiver_type != TYPE_STRING) {
                error_exit("length requires String receiver", ERR_TYPE, __LINE__);
            }

            *result_type = TYPE_INT;
        }

        else {
            error_exit("Unknown member", ERR_UNDEFINED, __LINE__);
        }

        break;
    }

    case AST_IF: {
        if (expression->children_count < 2 || expression->children_count > 3 ||
            expression->children[0] == NULL || expression->children[1] == NULL) {
            error_exit("Invalid if expression", ERR_INTERNAL, __LINE__);
        }

        var_type cond_type;
        get_expression_type(expression->children[0], &cond_type);
        if (cond_type != TYPE_BOOL) {
            error_exit("If condition must be Boolean", ERR_TYPE, __LINE__);
        }

        block_result_t then_res = block_result(expression->children[1]);
        expression->children[1]->data_type = then_res.type;

        block_result_t else_res = {TYPE_UNIT, false};
        if (expression->children_count == 3) {
            if (expression->children[2] == NULL) {
                error_exit("Invalid else branch", ERR_INTERNAL, __LINE__);
            }
            if (expression->children[2]->type == AST_IF) {
                var_type else_if_type;
                get_expression_type(expression->children[2], &else_if_type);
                else_res.type = else_if_type;
                else_res.returns = false;
            } else {
                else_res = block_result(expression->children[2]);
            }
            expression->children[2]->data_type = else_res.type;
        }

        block_result_t combined = combine_branches(then_res, else_res);
        *result_type = combined.type;
        break;
    }

    default:
        error_exit("Invalid expression node", ERR_INTERNAL, __LINE__);
    }

    expression->data_type = *result_type;
    return ERR_NONE;
}

// statement check

static ErrorCode statement_check(ASTNode *statement) {
    if (statement == NULL) {
        error_exit("Invalid statement node", ERR_INTERNAL, __LINE__);
    }

    switch (statement->type) {

    case AST_EXPRESSION_STATEMENT: {
        if (statement->children_count != 1) {
            error_exit("Invalid expression statement", ERR_INTERNAL, __LINE__);
        }

        var_type type;
        expression_check(statement->children[0]);
        get_expression_type(statement->children[0], &type);

        statement->data_type = type;

        break;
    }

    case AST_VAR_DECL: {
        if (statement->value == NULL || statement->children_count != 2) {
            error_exit("Invalid variable declaration", ERR_INTERNAL, __LINE__);
        }

        var_type init_type;
        expression_check(statement->children[1]);
        get_expression_type(statement->children[1], &init_type);

        var_type declared_type = convert_type(statement->children[0]->value);
        var_type variable_type = init_type;

        if (declared_type != TYPE_UNKNOWN) {
            if (!type_fits(declared_type, init_type)) {
                error_exit("Initializer does not match the declared type", ERR_TYPE, __LINE__);
            }

            variable_type = declared_type;
        }

        if (variable_type == TYPE_UNKNOWN) {
            error_exit("Cannot deduce the variable type", ERR_TYPE, __LINE__);
        }

        statement->data_type = variable_type;

        // scope check
        if (scope_stack.top == NULL) {
            error_exit("No active scope", ERR_INTERNAL, __LINE__);
        }

        if (symtab_search(scope_stack.top->table, statement->value) != NULL) {
            error_exit("Variable redefined in the same scope", ERR_REDEFINED, __LINE__);
        }

        data_var_t *variable =
            create_variable(variable_type, statement->is_mutable, true);
        scope_stack.top->table = insert_var(scope_stack.top->table, statement->value, variable);

        break;
    }

    case AST_ASSIGNMENT: {
        if (statement->value == NULL || statement->children_count != 1) {
            error_exit("Invalid assignment", ERR_INTERNAL, __LINE__);
        }

        node_t *variable_node =
            scope_stack_search(&scope_stack, statement->value);
        if (variable_node == NULL || variable_node->type != VARIABLE) {
            error_exit("Assignment to an undefined variable", ERR_UNDEFINED, __LINE__);
        }

        data_var_t *variable = (data_var_t *)variable_node->data;
        if (!variable->is_modifiable) {
            error_exit("Assignment to an immutable variable", ERR_ASSIGN, __LINE__);
        }

        var_type assignment_type;
        expression_check(statement->children[0]);
        get_expression_type(statement->children[0], &assignment_type);

        if (!type_fits(variable->type, assignment_type)) {
            error_exit("Assigned uncompatible type", ERR_TYPE, __LINE__);
        }
        statement->data_type = variable->type;

    } break;

    default:
        error_exit("Unexpected statement", ERR_INTERNAL, __LINE__);
    }
    return ERR_NONE;
}

// cycle check

static ErrorCode cycle_check(ASTNode *cycle_node) {
    if (cycle_node == NULL) {
        error_exit("Invalid statement node", ERR_INTERNAL, __LINE__);
    }

    switch (cycle_node->type) {
    case AST_WHILE: {
        if (cycle_node->children_count != 2 ||
            cycle_node->children[0] == NULL ||
            cycle_node->children[1] == NULL) {
            error_exit("Invalid while node", ERR_INTERNAL, __LINE__);
        }

        // condition
        expression_check(cycle_node->children[0]);
        var_type while_true;
        get_expression_type(cycle_node->children[0], &while_true);

        if (while_true != TYPE_BOOL) {
            error_exit("While condition must be Boolean", ERR_TYPE, __LINE__);
        }

        block_check(cycle_node->children[1]);
    }

    break;

    case AST_IF: {
        if (cycle_node->children_count < 2 || cycle_node->children_count > 3 ||
            cycle_node->children[0] == NULL ||
            cycle_node->children[1] == NULL) {
            error_exit("Invalid if node", ERR_INTERNAL, __LINE__);
        }

        expression_check(cycle_node->children[0]);

        var_type if_type;
        get_expression_type(cycle_node->children[0], &if_type);

        if (if_type != TYPE_BOOL) {
            error_exit("If condition must be Boolean", ERR_TYPE, __LINE__);
        }

        block_check(cycle_node->children[1]);

        if (cycle_node->children_count == 3) {
            ASTNode *else_branch = cycle_node->children[2];

            if (else_branch == NULL) {
                error_exit("Invalid else branch", ERR_INTERNAL, __LINE__);
            }

            if (else_branch->type == AST_IF) {
                cycle_check(else_branch);
            } else {
                block_check(else_branch);
            }
        }
    } break;

    case AST_FOR: {
        if (cycle_node->children_count != 6) {
            error_exit("Invalid while node", ERR_INTERNAL, __LINE__);
        }

        for (size_t i = 0; i < 4; i++) {
            if (cycle_node->children[i] == NULL) {
                error_exit("Invalid for child", ERR_INTERNAL, __LINE__);
            }
        }

        ASTNode *loop_variable = cycle_node->children[0];
        ASTNode *step = cycle_node->children[3];
        ASTNode *guards = cycle_node->children[4];

        if (loop_variable->type != AST_IDENTIFIER ||
            loop_variable->value == NULL || guards->type != AST_ARGUMENT_LIST) {
            error_exit("Invalid for node", ERR_INTERNAL, __LINE__);
        }

        // start, end and step are evaluated once, BEFORE the loop variable
        // exists -> checked outside of the loop scope; all of them must be Int
        for (size_t i = 1; i <= 3; i++) {
            var_type bound_type;
            expression_check(cycle_node->children[i]);
            get_expression_type(cycle_node->children[i], &bound_type);

            if (bound_type != TYPE_INT) {
                error_exit("For range and step must be Int", ERR_TYPE, __LINE__);
            }
        }

        // a LITERAL zero step is error 10, a non-literal step is a runtime error 40 (codegen)
        if (step->type == AST_LITERAL && step->value != NULL &&
            strcmp(step->value, "0") == 0) {
            error_exit("For step must not be zero", ERR_OTHER, __LINE__);
        }

        // scope of the loop variable: new, Int, NOT modifiable
        scope_stack_push(&scope_stack, NULL);
        data_var_t *variable = create_variable(TYPE_INT, false, true);
        scope_stack.top->table = insert_var(scope_stack.top->table, loop_variable->value, variable);

        // guards see the loop variable and must be Boolean
        for (size_t g = 0; g < guards->children_count; g++) {
            var_type guard_type;
            expression_check(guards->children[g]);
            get_expression_type(guards->children[g], &guard_type);

            if (guard_type != TYPE_BOOL) {
                error_exit("For guard must be Boolean", ERR_TYPE, __LINE__);
            }
        }

        // the body block pushes its own scope inside the loop scope
        block_check(cycle_node->children[5]);

        scope_stack_pop(&scope_stack);
    } break;

    default:
        error_exit("Unexpected cycle node", ERR_INTERNAL, __LINE__);
    }

    return ERR_NONE;
}

//*******************/
// 3. entry point //
//*******************/


ErrorCode semantic_check(ASTNode *program) {
    if (program == NULL) {
        error_exit("Invalid program node", ERR_INTERNAL, __LINE__);
    }

    scope_stack_init(&scope_stack);
    current_function = NULL;
    symtab = init_builtin_func(NULL);

    collect_functions(program);

    for (size_t i = 0; i < program->children_count; i++) {
        function_body_check(program->children[i]);
    }

    current_function = NULL;
    return ERR_NONE;
}

// for codegen

symtab_t semantic_get_symtab(void) {
    return symtab;
}
/* Project: Compiler implementation for IFJ26 imperative language
 * File: codegen.c
 * Authors: Samuel Dinga (xdingas00)
 */

#include "ast.h"
#include "bst.h"
#include "codegen.h"
#include "error.h"
#include "symtable.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** Maximum number of active local variables tracked simultaneously in a
 * function*/
#define MAX_LOCAL_VARS 1024

/**
 * @brief Data sruct that represents an active local variable or parameter
 */
typedef struct {
    const char *name; /* Original variable name */
    int id;           /* Unique identifier used in variable naming (name$id) */
    int depth;        /* Depth at which the variable was declared */
    var_type type;    /* Data type of the variable */
} var_info;

/* Array of currently visible variables for variable shadowing resolution */
static var_info vars[MAX_LOCAL_VARS];

/* Current number of variables stored in vars[] */
static int var_counter = 0;

/* Counter assigning unique IDs to variables */
static int var_id_counter = 0;

/* Current block depth */
static int depth;

/* Indicates whether the now processed function is main */
static bool current_func_is_main = false;

/* Indicates what is the return type of the currently processed function */
static var_type current_func_ret_type = TYPE_UNKNOWN;

/* Pointer to global symbol table */
static symtab_t global_symtab = NULL;

/* Counter for generating unique labels (L_if_1, L_while_cond_2, ...) */
static int label_counter = 0;

/**
 * @brief Helper function to create unique labels.
 * @param prefix Label description (if, else, ...)
 * @param output Tells us where to store the label.
 * @param out_size Size of the label including \0.
 */
void create_unique_label(const char *prefix, char *output, size_t out_size) {
    snprintf(output, out_size, "$%s_%d", prefix, label_counter++);
}

/**
 * @brief Adds a variable to the vars[] array.
 * @param name Variable name.
 * @param id Unique variable identifier.
 * @param type Data type of the variable.
 */
static void add_var(const char *name, int id, var_type type) {
    if (name == NULL)
        return;
    if (var_counter >= MAX_LOCAL_VARS) {
        error_exit("Too many local variables", ERR_INTERNAL, __LINE__);
    }
    vars[var_counter].name = name;
    vars[var_counter].id = id;
    vars[var_counter].type = type;
    vars[var_counter].depth = depth;
    var_counter++;
}

/**
 * @brief Resets the vars[] array.
 */
static void clear_vars() {
    var_counter = 0;
    var_id_counter = 0;
}

/**
 * @brief Searches for the innermost variable with the given name.
 * @param name Name of the searched variable.
 * @return Pointer to matching var_info entry or NULL if not found.
 */
static var_info *get_var(const char *name) {
    if (name == NULL)
        return NULL; /* Look for better alternatives */
    var_info *ret = NULL;
    for (int i = var_counter - 1; i >= 0; i--) {
        if (strcmp(vars[i].name, name) == 0) {
            ret = &(vars[i]);
            break;
        }
    }
    return ret;
}

/**
 * @brief Prints the IFJcode26 header
 */
static void print_header() {
    printf(".IFJcode26\n"
           "DEFVAR GF@__TMP1\n"
           "DEFVAR GF@__TMP2\n"
           "DEFVAR GF@__TMP3\n"
           "DEFVAR GF@__TRASH\n"
           "JUMP $main\n");
}

/**
 * @brief Goes through a function's AST block and declares all local and loop
 * variables.
 * @param block AST node of the function block.
 */
static void print_defvars(ASTNode *block) {
    if (block == NULL)
        return;

    if (block->type == AST_VAR_DECL) { /* Declaring function variables */
        block->var_id = var_id_counter;
        var_id_counter++;
        printf("DEFVAR LF@%s$%d\n", block->value, block->var_id);
    } else if (block->type == AST_FOR) { /* Declaring loop variables */
        block->var_id = var_id_counter;
        var_id_counter++;
        printf("DEFVAR LF@%s$%d\n", block->children[0]->value, block->var_id);
        printf("DEFVAR LF@__for_end$%d\n", block->var_id);
        printf("DEFVAR LF@__for_step$%d\n", block->var_id);
    }
    /* Calling this function on all children to cover the whole block */
    for (size_t i = 0; i < block->children_count; i++) {
        print_defvars(block->children[i]);
    }
}

/**
 * @brief Pushes an integer literal on data stack.
 * @param raw Raw string representation of the integer value.
 */
static void push_int_literal(const char *raw) {
    printf("PUSHS int@");
    if (raw != NULL) {
        for (size_t i = 0; i < strlen(raw); i++) {
            if (raw[i] != '_') {
                putchar(raw[i]);
            }
        }
    }
    putchar('\n');
}

/**
 * @brief Pushes a double literal on data stack.
 * @param raw Raw string representation of the float literal.
 */
static void push_double_literal(const char *raw) {
    if (raw == NULL) {
        printf("PUSHS float@0x0p+0\n");
        return;
    }

    char clean[128];
    size_t j = 0;

    for (size_t i = 0; i < strlen(raw) && j < sizeof(clean) - 1; i++) {
        if (raw[i] != '_' && raw[i] != 'd' && raw[i] != 'D') {
            clean[j] = raw[i];
            j++;
        }
    }
    clean[j] = '\0';
    double value = strtod(clean, NULL);
    printf("PUSHS float@%a\n", value);
}

/**
 * @brief Pushes a string literal on data stack.
 * @param raw Raw string literal.
 */
static void push_string_literal(const char *raw) {
    printf("PUSHS string@");
    if (raw != NULL) {
        for (size_t i = 0; i < strlen(raw); i++) {
            char c = raw[i];
            if (c <= 32 || c == 35 || c == 92) {
                printf("\\%03d", c);
            } else {
                putchar(c);
            }
        }
    }

    putchar('\n');
}

/* Forward declarations of function used before their definition */
static void gen_expression(ASTNode *expr);
static void gen_block(ASTNode *block, bool keep_val);

/**
 * @brief Generates code for a function call, pushes arguments left-to-right on
 * the data stack.
 *
 * Performes 'int' to 'double' conversion when an argument of 'TYPE_INT' is
 * passed to a parameter declared as 'TYPE_DOUBLE' in the global symbol table.
 *
 * @param call AST node of type 'AST_FUNCTION_CALL'.
 */
static void gen_function_call(ASTNode *call) {
    if (call == NULL)
        return;

    /* Search the symtable for function inforamation */
    data_func_t *f = NULL;
    if (global_symtab != NULL) {
        node_t *f_sym = symtab_search(global_symtab, call->value);
        if (f_sym != NULL && f_sym->type == FUNCTION) {
            f = (data_func_t *)f_sym->data;
        }
    }

    param_group_t *group = (f != NULL) ? f->param_groups : NULL;

    /* Goes through all AST_ARGUMENT_LIST type AST nodes and pushes arguments
     * onto stack*/
    for (size_t i = 0; i < call->children_count; i++) {
        ASTNode *args = call->children[i];
        if (args->type == AST_ARGUMENT_LIST) {
            param_t *params = (group != NULL) ? group->params : NULL;
            for (size_t j = 0; j < args->children_count; j++) {
                gen_expression(args->children[j]);
                /* Compare the data types. If necessary convert int to float */
                if (params != NULL && params->type == TYPE_DOUBLE &&
                    args->children[j]->data_type == TYPE_INT) {
                    printf("INT2FLOATS\n");
                }
                if (params != NULL) {
                    params = params->next;
                }
            }
            if (group != NULL) {
                group = group->next;
            }
        }
    }

    printf("CALL $%s\n", call->value);
}

/**
 * @brief Makes sure that the numbers pushed on the stack are the correct type
 * for mixed int/float binary operations.
 *
 * Assumes that the left operand was pushed first.
 * Convert the 'int' operand to 'float'.
 *
 * @param left AST node of the left operand.
 * @param right AST node of the right operand.
 */
static void correct_number_types(ASTNode *left, ASTNode *right) {
    if (left == NULL || right == NULL)
        return;
    if (left->data_type == TYPE_DOUBLE && right->data_type == TYPE_INT) {
        printf("INT2FLOATS\n");
    } else if (left->data_type == TYPE_INT && right->data_type == TYPE_DOUBLE) {
        printf("POPS GF@__TMP1\n"
               "INT2FLOATS\n"
               "PUSHS GF@__TMP1\n");
    }
}

/**
 * @brief Generates stack-based instuctions for evaluating an expression AST
 * node.
 *
 * Leaves the resulting value on top of the data stack.
 *
 * @param expr AST node of the evaluated expression.
 */
static void gen_expression(ASTNode *expr) {
    if (expr == NULL)
        return;

    switch (expr->type) {

    case AST_LITERAL:
        if (expr->value == NULL || strcmp(expr->value, "()") == 0 ||
            expr->data_type == TYPE_UNIT) {
            printf("PUSHS nil@nil\n");
        } else if (expr->data_type == TYPE_INT) {
            push_int_literal(expr->value);
        } else if (expr->data_type == TYPE_DOUBLE) {
            push_double_literal(expr->value);
        } else if (expr->data_type == TYPE_STRING) {
            push_string_literal(expr->value);
        } else if (expr->data_type == TYPE_BOOL) {
            printf("PUSHS bool@%s\n", expr->value);
        }
        break;

    case AST_IDENTIFIER: {
        var_info *var = get_var(expr->value);
        if (var != NULL) {
            printf("PUSHS LF@%s$%d\n", var->name, var->id);
        } else if (global_symtab != NULL &&
                   symtab_search(global_symtab, expr->value) != NULL) {
            printf("CALL $%s\n", expr->value);
        } else {
            printf("PUSHS LF@%s\n", expr->value);
        }
        break;
    }
    case AST_FUNCTION_CALL:
        gen_function_call(expr);
        break;

    case AST_UNARY_OP:
        if (strcmp(expr->value, "-") == 0) {
            if (expr->children[0]->data_type == TYPE_DOUBLE) {
                printf("PUSHS float@0x0p+0\n");
            } else {
                printf("PUSHS int@0\n");
            }
            gen_expression(expr->children[0]);
            printf("SUBS\n");
        } else if (strcmp(expr->value, "!") == 0) {
            gen_expression(expr->children[0]);
            printf("NOTS\n");
        } else {
            gen_expression(expr->children[0]);
        }
        break;

    case AST_BINARY_OP: {
        ASTNode *left = expr->children[0];
        ASTNode *right = expr->children[1];
        char *op = expr->value;

        /* Short && (BOOLTHEN) */
        if (strcmp(op, "&&") == 0) {
            char lbl_false[64], lbl_end[64];
            create_unique_label("and_false", lbl_false, sizeof(lbl_false));
            create_unique_label("and_end", lbl_end, sizeof(lbl_end));

            gen_expression(left);
            printf("PUSHS bool@false\n"
                   "JUMPIFEQS %s\n",
                   lbl_false);
            gen_expression(right);
            printf("JUMP %s\n"
                   "LABEL %s\n"
                   "PUSHS bool@false\n"
                   "LABEL %s\n",
                   lbl_end, lbl_false, lbl_end);
            break;
        }

        /* Short || (BOOLTHEN) */
        if (strcmp(op, "||") == 0) {
            char lbl_true[64], lbl_end[64];
            create_unique_label("or_true", lbl_true, sizeof(lbl_true));
            create_unique_label("or_end", lbl_end, sizeof(lbl_end));

            gen_expression(left);
            printf("PUSHS bool@true\n"
                   "JUMPIFEQS %s\n",
                   lbl_true);
            gen_expression(right);
            printf("JUMP %s\n"
                   "LABEL %s\n"
                   "PUSHS bool@true\n"
                   "LABEL %s\n",
                   lbl_end, lbl_true, lbl_end);
            break;
        }

        gen_expression(left);
        gen_expression(right);

        if (strcmp(op, "+") == 0 && left->data_type == TYPE_STRING) {
            printf("POPS GF@__TMP2\n"
                   "POPS GF@__TMP1\n"
                   "CONCAT GF@__TMP1 GF@__TMP1 GF@__TMP2\n"
                   "PUSHS GF@__TMP1\n");
            break;
        }

        correct_number_types(left, right);

        if (strcmp(op, "+") == 0) {
            printf("ADDS\n");
        } else if (strcmp(op, "-") == 0) {
            printf("SUBS\n");
        } else if (strcmp(op, "*") == 0) {
            printf("MULS\n");
        } else if (strcmp(op, "/") == 0) {
            if (expr->data_type == TYPE_INT ||
                (left->data_type == TYPE_INT && right->data_type == TYPE_INT)) {
                printf("IDIVS\n");
            } else {
                printf("DIVS\n");
            }
        } else if (strcmp(op, "<") == 0) {
            printf("LTS\n");
        } else if (strcmp(op, ">") == 0) {
            printf("GTS\n");
        } else if (strcmp(op, "==") == 0) {
            printf("EQS\n");
        } else if (strcmp(op, "!=") == 0) {
            printf("EQS\n"
                   "NOTS\n");
        } else if (strcmp(op, "<=") == 0) {
            printf("GTS\n"
                   "NOTS\n");
        } else if (strcmp(op, ">=") == 0) {
            printf("LTS\n"
                   "NOTS\n");
        }
        break;
    }

    /* VALMEM */
    case AST_MEMBER_ACCESS: {
        gen_expression(expr->children[0]);

        if (strcmp(expr->value, "toString") == 0) {
            printf("CALL $toStr\n");
        } else if (strcmp(expr->value, "toInt") == 0) {
            printf("FLOAT2INTS\n");
        } else if (strcmp(expr->value, "length") == 0) {
            printf("POPS GF@__TMP1\n"
                   "STRLEN GF@__TMP1 GF@__TMP1\n"
                   "PUSHS GF@__TMP1\n");
        } else if (strcmp(expr->value, "floor") == 0) {
            char lbl_good[64];
            create_unique_label("floor_good", lbl_good, sizeof(lbl_good));
            printf("POPS GF@__TMP1\n"
                   "FLOAT2INT GF@__TMP2 GF@__TMP1\n"
                   "INT2FLOAT GF@__TMP2 GF@__TMP2\n"
                   "JUMPIFEQ %s GF@__TMP1 GF@__TMP2\n"
                   "GT GF@__TMP3 GF@__TMP2 GF@__TMP1\n"
                   "JUMPIFNEQ %s GF@__TMP3 bool@true\n"
                   "SUB GF@__TMP2 GF@__TMP2 float@0x1p+0\n"
                   "LABEL %s\n"
                   "PUSHS GF@__TMP2\n",
                   lbl_good, lbl_good, lbl_good);
        }
        break;
    }

    /* Conditional 'if-then-else' expression (CONTROL) */
    case AST_IF: {
        char lbl_else[64], lbl_end[64];
        create_unique_label("if_expr_else", lbl_else, sizeof(lbl_else));
        create_unique_label("if_expr_end", lbl_end, sizeof(lbl_end));

        gen_expression(expr->children[0]);
        /* Check if expression is true */
        printf("PUSHS bool@true\n"
               "JUMPIFNEQS %s\n",
               lbl_else);

        /* If expression is true */
        gen_block(expr->children[1], true);
        if (expr->data_type == TYPE_DOUBLE &&
            expr->children[1]->data_type == TYPE_INT) {
            printf("INT2FLOATS\n");
        }
        printf("JUMP %s\n", lbl_end);

        /* If expression is false */
        printf("LABEL %s\n", lbl_else);
        /* Check if there even is else */
        if (expr->children_count > 2 && expr->children[2] != NULL) {
            gen_block(expr->children[2], true);
            if (expr->data_type == TYPE_DOUBLE &&
                expr->children[2]->data_type == TYPE_INT) {
                printf("INT2FLOATS\n");
            }
        }

        printf("LABEL %s\n", lbl_end);
        break;
    }

    default:
        break;
    }
}

/**
 * @brief Pops function arguments from data stack to local variables in reverse
 * order. Because callers push arguments left-to-right, the rightmost argument
 * is popped first.
 *
 * @param AST node of type 'AST_PARAMETER_LIST' containing parameters.
 */
static void pop_args_from_stack(ASTNode *params) {
    if (params == NULL)
        return;
    for (int i = params->children_count - 1; i >= 0; i--) {
        ASTNode *param = params->children[i];
        printf("POPS LF@%s$%d\n", param->value, param->var_id);
    }
}

/**
 * @brief Generates instructions for a 'for' loop (CONTROL).
 *
 * Supports inclusive 'to' and exclusive 'until' bounds, positive and negative
 * steps, checking for zero step (EXIT int@40) and optional loop guads (if).
 *
 * @param for_node AST node of type 'AST_FOR'.
 * @param keep_value If true pushes 'nil@nil' onto stack after loop ends.
 */
static void gen_for(ASTNode *for_node, bool keep_value) {
    int id = for_node->var_id;
    char *var_name = for_node->children[0]->value;
    ASTNode *start = for_node->children[1];
    ASTNode *end = for_node->children[2];
    ASTNode *step = for_node->children[3];
    ASTNode *guards = for_node->children[4];
    ASTNode *body = for_node->children[5];
    bool is_until =
        (for_node->value != NULL && strcmp(for_node->value, "until") == 0);
    char lbl_step_ok[64], lbl_cond[64], lbl_neg[64], lbl_guards[64],
        lbl_step[64], lbl_end[64];
    create_unique_label("for_step_ok", lbl_step_ok, sizeof(lbl_step_ok));
    create_unique_label("for_cond", lbl_cond, sizeof(lbl_cond));
    create_unique_label("for_neg", lbl_neg, sizeof(lbl_neg));
    create_unique_label("for_guards", lbl_guards, sizeof(lbl_guards));
    create_unique_label("for_step", lbl_step, sizeof(lbl_step));
    create_unique_label("for_end", lbl_end, sizeof(lbl_end));

    gen_expression(start);
    printf("POPS LF@%s$%d\n", var_name, id);

    gen_expression(end);
    printf("POPS LF@__for_end$%d\n", id);

    gen_expression(step);
    printf("POPS LF@__for_step$%d\n", id);

    /*Error caused by step = 0 */
    printf("JUMPIFNEQ %s LF@__for_step$%d int@0\n"
           "EXIT int@40\n"
           "LABEL %s\n",
           lbl_step_ok, id, lbl_step_ok);

    /* Cycle condition for positive and negative step */
    printf("LABEL %s\n"
           "GT GF@__TMP1 LF@__for_step$%d int@0\n"
           "JUMPIFNEQ %s GF@__TMP1 bool@true\n",
           lbl_cond, id, lbl_neg);

    /* step > 0 */
    if (is_until) {
        printf("LT GF@__TMP1 LF@%s$%d LF@__for_end$%d\n"
               "JUMPIFNEQ %s GF@__TMP1 bool@true\n",
               var_name, id, id, lbl_end);
    } else {
        printf("GT GF@__TMP1 LF@%s$%d LF@__for_end$%d\n"
               "JUMPIFEQ %s GF@__TMP1 bool@true\n",
               var_name, id, id, lbl_end);
    }
    printf("JUMP %s\n", lbl_guards);

    /* step < 0 */
    printf("LABEL %s\n", lbl_neg);
    if (is_until) {
        printf("GT GF@__TMP1 LF@%s$%d LF@__for_end$%d\n"
               "JUMPIFNEQ %s GF@__TMP1 bool@true\n",
               var_name, id, id, lbl_end);
    } else {
        printf("LT GF@__TMP1 LF@%s$%d LF@__for_end$%d\n"
               "JUMPIFEQ %s GF@__TMP1 bool@true\n",
               var_name, id, id, lbl_end);
    }

    printf("LABEL %s\n", lbl_guards);
    /* Increasing the level of depth */
    depth++;
    add_var(var_name, id, TYPE_INT);

    if (guards != NULL) {
        for (size_t i = 0; i < guards->children_count; i++) {
            gen_expression(guards->children[i]);
            printf("PUSHS bool@true\n"
                   "JUMPIFNEQS %s\n",
                   lbl_step);
        }
    }

    gen_block(body, false);

    /* Removing all active variables on the current depth level */
    while (var_counter > 0 && vars[var_counter - 1].depth == depth) {
        var_counter--;
    }

    /* Decreasing the level of depth */
    depth--;

    /* Cycle step */
    printf("LABEL %s\n"
           "ADD LF@%s$%d LF@%s$%d LF@__for_step$%d\n"
           "JUMP %s\n"
           "LABEL %s\n",
           lbl_step, var_name, id, var_name, id, id, lbl_cond, lbl_end);

    if (keep_value) {
        printf("PUSHS nil@nil\n");
    }
}

/**
 * @brief Generates instructions for a statement inside a block.
 * @param func_part AST node representing a statement to generate.
 * @param keep_value Tells us whether to keep the statement's resulting value.
 */
static void gen_func_part(ASTNode *func_part, bool keep_value) {
    if (func_part == NULL)
        return;

    switch (func_part->type) {

    case AST_FUNCTION_CALL:
        gen_function_call(func_part);
        if (!keep_value) {
            printf("POPS GF@__TRASH\n");
        }
        break;

    case AST_VAR_DECL: {
        ASTNode *expression = func_part->children[1];
        gen_expression(expression);

        if (func_part->data_type == TYPE_DOUBLE &&
            expression->data_type == TYPE_INT) {
            printf("INT2FLOATS\n");
        }

        /* Determines the data type of the variabe if its type is 'TYPE_UNKNOWN'
         * or 'TYPE_ANY' */
        var_type final = (func_part->data_type != TYPE_UNKNOWN &&
                          func_part->data_type != TYPE_ANY)
                             ? func_part->data_type
                             : expression->data_type;
        add_var(func_part->value, func_part->var_id, final);

        printf("POPS LF@%s$%d\n", func_part->value, func_part->var_id);
        if (keep_value) {
            printf("PUSHS nil@nil\n");
        }
        break;
    }

    case AST_ASSIGNMENT: {
        var_info *var = get_var(func_part->value);
        ASTNode *expr = func_part->children[0];
        gen_expression(expr);

        if (var != NULL && var->type == TYPE_DOUBLE &&
            expr->data_type == TYPE_INT) {
            printf("INT2FLOATS\n");
        }
        if (var != NULL) {
            printf("POPS LF@%s$%d\n", var->name, var->id);
        } else {
            printf("POPS LF@%s\n", func_part->value);
        }

        if (keep_value) {
            printf("PUSHS nil@nil\n");
        }

        break;
    }

    case AST_EXPRESSION_STATEMENT:
        gen_expression(func_part->children[0]);
        if (!keep_value) {
            printf("POPS GF@__TRASH\n");
        }
        break;

    /* Return in the middle of the function */
    case AST_RETURN:
        if (current_func_is_main) {
            if (func_part->children_count > 0) {
                gen_expression(func_part->children[0]);
                printf("POPS GF@__TRASH\n");
            }
            printf("POPFRAME\n"
                   "CLEARS\n"
                   "EXIT int@0\n");
        } else {
            if (func_part->children_count == 0 ||
                current_func_ret_type == TYPE_UNIT) {
                if (func_part->children_count > 0) {
                    gen_expression(func_part->children[0]);
                    printf("POPS GF@__TRASH\n");
                }
                printf("PUSHS nil@nil\n");
            } else {
                gen_expression(func_part->children[0]);
                if (current_func_ret_type == TYPE_DOUBLE &&
                    func_part->children[0]->data_type == TYPE_INT) {
                    printf("INT2FLOATS\n");
                }
            }
            printf("POPFRAME\n"
                   "RETURN\n");
        }
        break;

    case AST_IF: {
        char lbl_else[64], lbl_end[64];
        create_unique_label("if_else", lbl_else, sizeof(lbl_else));
        create_unique_label("if_end", lbl_end, sizeof(lbl_end));

        gen_expression(func_part->children[0]);
        /* Deciding whether the expression is true or false */
        printf("PUSHS bool@true\n"
               "JUMPIFNEQS %s\n", /* If false jump to lbl_else */
               lbl_else);

        /* If 'true' block */
        gen_block(func_part->children[1], keep_value);
        if (keep_value && func_part->data_type == TYPE_DOUBLE &&
            func_part->children[1]->data_type == TYPE_INT) {
            printf("INT2FLOATS\n");
        }
        printf("JUMP %s\n", lbl_end);

        /* If 'false-else' block */
        printf("LABEL %s\n", lbl_else);
        /* Check if there even is an 'else' block */
        if (func_part->children_count > 2) {
            gen_block(func_part->children[2], keep_value);
            if (keep_value && func_part->data_type == TYPE_DOUBLE &&
                func_part->children[2]->data_type == TYPE_INT) {
                printf("INT2FLOATS\n");
            }
        } else if (keep_value) {
            printf("PUSHS nil@nil\n");
        }
        printf("LABEL %s\n", lbl_end);

        break;
    }

    case AST_WHILE: {
        char lbl_beg[64], lbl_end[64];
        create_unique_label("while_beg", lbl_beg, sizeof(lbl_beg));
        create_unique_label("while_end", lbl_end, sizeof(lbl_end));

        /* Begin */
        printf("LABEL %s\n", lbl_beg);
        /* Check condition */
        gen_expression(func_part->children[0]);
        printf("PUSHS bool@true\n"
               "JUMPIFNEQS %s\n",
               lbl_end);

        gen_block(func_part->children[1], false);
        printf("JUMP %s\n"
               "LABEL %s\n",
               lbl_beg, lbl_end);

        if (keep_value) {
            printf("PUSHS nil@nil\n");
        }

        break;
    }

    case AST_FOR:
        gen_for(func_part, keep_value);
        break;

    default:
        break;
    }
}

/**
 * @brief Generates code for the given block and manages variable depth level.
 *
 * Increments the depth on entry and removes all active local variables on exit.
 * If 'keep_val' is true, it preserves the result of the final statement on the
 * data stack.
 *
 * @param block AST node of type 'AST_BLOCK'.
 * @param keep_val If true, preserves the value of the final statement on stack.
 */
static void gen_block(ASTNode *block, bool keep_val) {
    if (block == NULL || block->children_count == 0) {
        if (keep_val) {
            printf("PUSHS nil@nil\n");
        }
        return;
    }

    if (block->type != AST_BLOCK) {
        gen_func_part(block, keep_val);
        return;
    }

    depth++;

    for (size_t i = 0; i < block->children_count; i++) {
        bool is_last = (i == block->children_count - 1);
        ASTNode *func_part = block->children[i];
        gen_func_part(func_part, keep_val && is_last);
    }

    while (var_counter > 0 && vars[var_counter - 1].depth == depth) {
        var_counter--;
    }
    depth--;
}

/**
 * @brief Generates the instructions for a user-defined function or '@main'.
 *
 * Sets up the local frame, declares all parameters and local variables, pops
 * arguments from the data stack, generates the function body and generates
 * 'EXIT' or 'RETURN'
 *
 * @param function AST node of type 'AST_FUNCTION'.
 */
static void gen_function(ASTNode *function) {

    /* function->children = [..., PARAM_LIST, PARAM_LIST, BLOCK] */
    ASTNode *block = function->children[function->children_count - 1];

    /* Resets the array of active local variables */
    clear_vars();
    depth = 0;

    current_func_is_main = function->is_main;
    current_func_ret_type = function->data_type;

    if (function->is_main) {
        printf("LABEL $main\n");
    } else {
        printf("LABEL $%s\n", function->value);
    }

    /* Creates the local frame */
    printf("CREATEFRAME\n"
           "PUSHFRAME\n");

    /* Declaring argument variables */
    for (size_t i = 0; i < function->children_count; i++) {
        ASTNode *child = function->children[i];
        if (child != NULL && child->type == AST_PARAMETER_LIST) {
            for (size_t j = 0; j < child->children_count; j++) {
                ASTNode *parameter = child->children[j];
                parameter->var_id = var_id_counter;
                var_id_counter++;
                add_var(parameter->value, parameter->var_id,
                        parameter->data_type);
                printf("DEFVAR LF@%s$%d\n", parameter->value,
                       parameter->var_id);
            }
        }
    }

    /* Declaring local and loop variables */
    print_defvars(block);

    /* Popping argument values from the data stack */
    for (int i = function->children_count - 1; i >= 0; i--) {
        ASTNode *child = function->children[i];
        if (child != NULL && child->type == AST_PARAMETER_LIST) {
            pop_args_from_stack(child);
        }
    }

    /* Has unit return value */
    bool is_unit = (function->is_main || (function->data_type == TYPE_UNIT));

    /* Generates the function block */
    gen_block(block, !is_unit);

    /* Main function clears the data stack and exits the program */
    if (current_func_is_main) {
        printf("POPFRAME\n"
               "CLEARS\n"
               "EXIT int@0\n");
    } else {
        if (is_unit) {
            printf("PUSHS nil@nil\n");
        } else if (current_func_ret_type == TYPE_DOUBLE &&
                   block->data_type == TYPE_INT) {
            printf("INT2FLOATS\n");
        }
        printf("POPFRAME\n"
               "RETURN\n");
    }
}

/**
 * #brief Generates all built-in functions.
 */
static void print_builtin_functions() {
    /* print(value: Any): Unit */
    printf("\nLABEL $print\n"
           "POPS GF@__TMP1\n"
           "TYPE GF@__TMP2 GF@__TMP1\n"
           "JUMPIFNEQ $print_val GF@__TMP2 string@nil\n"
           "WRITE string@()\n"
           "JUMP $print_end\n"
           "LABEL $print_val\n"
           "WRITE GF@__TMP1\n"
           "LABEL $print_end\n"
           "PUSHS nil@nil\n"
           "RETURN\n");

    /* toStr(value: Any): String */
    printf("\nLABEL $toStr\n"
           "POPS GF@__TMP1\n"
           "TYPE GF@__TMP2 GF@__TMP1\n"
           "JUMPIFEQ $tostr_nil GF@__TMP2 string@nil\n"
           "JUMPIFEQ $tostr_bool GF@__TMP2 string@bool\n"
           "JUMPIFEQ $tostr_int GF@__TMP2 string@int\n"
           "JUMPIFEQ $tostr_float GF@__TMP2 string@float\n"
           "PUSHS GF@__TMP1\n"
           "RETURN\n"
           "LABEL $tostr_nil\n"
           "PUSHS string@()\n"
           "RETURN\n"
           "LABEL $tostr_bool\n"
           "JUMPIFEQ $tostr_true GF@__TMP1 bool@true\n"
           "PUSHS string@false\n"
           "RETURN\n"
           "LABEL $tostr_true\n"
           "PUSHS string@true\n"
           "RETURN\n"
           "LABEL $tostr_int\n"
           "INT2STR GF@__TMP1 GF@__TMP1\n"
           "PUSHS GF@__TMP1\n"
           "RETURN\n"
           "LABEL $tostr_float\n"
           "FLOAT2STR GF@__TMP1 GF@__TMP1\n"
           "PUSHS GF@__TMP1\n"
           "RETURN\n");

    /* toInt(value: Double): Int */
    printf("\nLABEL $toInt\n"
           "FLOAT2INTS\n"
           "RETURN\n");

    /* readLine(): String in specification it is said that it corresponds with
     * READ but READ on EOF returns nil instead of an empty string*/
    printf("\nLABEL $readLine\n"
           "READ GF@__TMP1 string\n"
           "TYPE GF@__TMP2 GF@__TMP1\n"
           "JUMPIFNEQ $readLine_ok GF@__TMP2 string@nil\n"
           "PUSHS string@\n"
           "RETURN\n"
           "LABEL $readLine_ok\n"
           "PUSHS GF@__TMP1\n"
           "RETURN\n");

    /* readInt(): Int */
    printf("\nLABEL $readInt\n"
           "READ GF@__TMP1 int\n"
           "TYPE GF@__TMP2 GF@__TMP1\n"
           "JUMPIFNEQ $readint_ok GF@__TMP2 string@nil\n"
           "PUSHS int@0\n"
           "RETURN\n"
           "LABEL $readint_ok\n"
           "PUSHS GF@__TMP1\n"
           "RETURN\n");

    /* readDouble(): Double */
    printf("\nLABEL $readDouble\n"
           "READ GF@__TMP1 float\n"
           "TYPE GF@__TMP2 GF@__TMP1\n"
           "JUMPIFNEQ $readdouble_ok GF@__TMP2 string@nil\n"
           "PUSHS float@0x0p+0\n"
           "RETURN\n"
           "LABEL $readdouble_ok\n"
           "PUSHS GF@__TMP1\n"
           "RETURN\n");

    /* readBoolean(): Boolean */
    printf("\nLABEL $readBoolean\n"
           "READ GF@__TMP1 bool\n"
           "TYPE GF@__TMP2 GF@__TMP1\n"
           "JUMPIFNEQ $readbool_ok GF@__TMP2 string@nil\n"
           "PUSHS bool@false\n"
           "RETURN\n"
           "LABEL $readbool_ok\n"
           "PUSHS GF@__TMP1\n"
           "RETURN\n");

    /* strLength(value: String): Int */
    printf("\nLABEL $strLength\n"
           "POPS GF@__TMP1\n"
           "STRLEN GF@__TMP1 GF@__TMP1\n"
           "PUSHS GF@__TMP1\n"
           "RETURN\n");

    /* subStr(value: String, start: Int, end: Int): String */
    printf("\nLABEL $subStr\n"
           "CREATEFRAME\n"
           "PUSHFRAME\n"
           "DEFVAR LF@end\n"
           "DEFVAR LF@start\n"
           "DEFVAR LF@s\n"
           "DEFVAR LF@len\n"
           "DEFVAR LF@res\n"
           "DEFVAR LF@ch\n"
           "DEFVAR LF@cmp\n"
           "POPS LF@end\n"
           "POPS LF@start\n"
           "POPS LF@s\n"
           "LT LF@cmp LF@start int@0\n"
           "JUMPIFEQ $substr_err LF@cmp bool@true\n"
           "LT LF@cmp LF@end int@0\n"
           "JUMPIFEQ $substr_err LF@cmp bool@true\n"
           "GT LF@cmp LF@start LF@end\n"
           "JUMPIFEQ $substr_err LF@cmp bool@true\n"
           "STRLEN LF@len LF@s\n"
           "GT LF@cmp LF@start LF@len\n"
           "JUMPIFEQ $substr_err LF@cmp bool@true\n"
           "GT LF@cmp LF@end LF@len\n"
           "JUMPIFEQ $substr_err LF@cmp bool@true\n"
           "MOVE LF@res string@\n"
           "LABEL $substr_loop\n"
           "JUMPIFEQ $substr_done LF@start LF@end\n"
           "GETCHAR LF@ch LF@s LF@start\n"
           "CONCAT LF@res LF@res LF@ch\n"
           "ADD LF@start LF@start int@1\n"
           "JUMP $substr_loop\n"
           "LABEL $substr_done\n"
           "PUSHS LF@res\n"
           "POPFRAME\n"
           "RETURN\n"
           "LABEL $substr_err\n"
           "EXIT int@40\n");

    /* ord(value: String, index: Int): Int */
    printf("\nLABEL $ord\n"
           "CREATEFRAME\n"
           "PUSHFRAME\n"
           "DEFVAR LF@idx\n"
           "DEFVAR LF@s\n"
           "DEFVAR LF@len\n"
           "DEFVAR LF@cmp\n"
           "POPS LF@idx\n"
           "POPS LF@s\n"
           "LT LF@cmp LF@idx int@0\n"
           "JUMPIFEQ $ord_invalid LF@cmp bool@true\n"
           "STRLEN LF@len LF@s\n"
           "LT LF@cmp LF@idx LF@len\n"
           "JUMPIFNEQ $ord_invalid LF@cmp bool@true\n"
           "STRI2INT LF@len LF@s LF@idx\n"
           "PUSHS LF@len\n"
           "POPFRAME\n"
           "RETURN\n"
           "LABEL $ord_invalid\n"
           "EXIT int@40\n");

    /* chr(code: Int): String */
    printf("\nLABEL $chr\n"
           "CREATEFRAME\n"
           "PUSHFRAME\n"
           "DEFVAR LF@code\n"
           "POPS LF@code\n"
           "INT2CHAR LF@code LF@code\n"
           "PUSHS LF@code\n"
           "POPFRAME\n"
           "RETURN\n");
}

/**
 * @brief Generates IFJcode26 and prints it on stdout
 * @param root Main program ASTNode.
 * @param global_symtable Global table of symbols.
 */
void generate_code(ASTNode *root, symtab_t global_symtable) {
    if (root == NULL || root->type != AST_PROGRAM)
        return;

    global_symtab = global_symtable;
    /* Prints the mandatory IFJcode26 header */
    print_header();

    for (size_t i = 0; i < root->children_count; i++) {
        ASTNode *child = root->children[i];
        if (child != NULL && child->type == AST_FUNCTION) {
            gen_function(child);
        }
    }

    print_builtin_functions();
}

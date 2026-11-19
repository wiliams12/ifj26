// Marco Suga - xsugama00
// main.c - entry point of the IFJ26 compiler.
// Pipeline: stdin -> scanner -> parser (AST) -> semantic analysis ->
// code generation (IFJcode26 on stdout). Errors go to stderr, the exit code
// is the error code (0 = success).
//AI GENERATED CODE USING PERPLEXITY- prompt: This is current version of the translator. Please rewrite our main so it works with the rest of the translator.

#include <stdio.h>
#include <string.h>

#include "ast.h"
#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"
#include "symtable.h"
#include "var_type.h"

// Converts a type name stored in AST_TYPE to var_type.
static var_type type_from_name(const char *name) {
    if (name == NULL)
        return TYPE_UNKNOWN;
    if (strcmp(name, "Int") == 0)
        return TYPE_INT;
    if (strcmp(name, "Double") == 0)
        return TYPE_DOUBLE;
    if (strcmp(name, "String") == 0)
        return TYPE_STRING;
    if (strcmp(name, "Boolean") == 0)
        return TYPE_BOOL;
    if (strcmp(name, "Unit") == 0)
        return TYPE_UNIT;
    return TYPE_UNKNOWN;
}

// semantic.c keeps its symbol table private (static), but generate_code()
// needs the global table to know parameter types of called functions (Int ->
// Double conversion of arguments). Therefore main builds the same table from
// the already checked AST: built-in functions + every user function with all
// of its parameter groups.
static symtab_t build_global_symtable(const ASTNode *root) {
    symtab_t table = init_builtin_func(NULL);

    for (size_t i = 0; i < root->children_count; i++) {
        ASTNode *function = root->children[i];

        if (function == NULL || function->type != AST_FUNCTION ||
            function->value == NULL)
            continue;

        data_func_t *data = create_function(TYPE_UNKNOWN);
        data->is_defined = true;
        data->is_main = function->is_main;
        data->node = function;

        // children of AST_FUNCTION: AST_PARAMETER_LIST*, AST_TYPE, AST_BLOCK
        for (size_t c = 0; c < function->children_count; c++) {
            ASTNode *list = function->children[c];

            if (list == NULL)
                continue;

            if (list->type == AST_TYPE) {
                data->return_type = type_from_name(list->value);
                continue;
            }

            if (list->type != AST_PARAMETER_LIST)
                continue;

            param_group_t *group = add_param_group(data);

            for (size_t p = 0; p < list->children_count; p++) {
                ASTNode *parameter = list->children[p];

                if (parameter == NULL || parameter->type != AST_PARAMETER ||
                    parameter->value == NULL ||
                    parameter->children_count == 0)
                    continue;

                add_param_to_group(group, parameter->value,
                                   type_from_name(parameter->children[0]->value));
            }
        }

        table = insert_func(table, function->value, data);
    }

    return table;
}

int main(void) {
    Parser parser;
    ASTNode *root = NULL;
    symtab_t global_symtable = NULL;
    ErrorCode err;

    // 1. scanner must be initialised before the parser reads the first token
    scanner_init();

    // 2. syntax analysis: the parser pulls tokens from stdin via next_token()
    parser_init(&parser, stdin);
    err = parse_program(&parser, &root);
    parser_free(&parser);

    if (err != ERR_NONE) {
        fprintf(stderr, "Parsing failed, error code %d.\n", err);
        scanner_free();
        return err;
    }

    // 3. semantic analysis (reports most errors itself through error_exit)
    err = semantic_check(root);
    if (err != ERR_NONE) {
        fprintf(stderr, "Semantic analysis failed, error code %d.\n", err);
        ast_free(root);
        scanner_free();
        return err;
    }

    // 4. code generation: IFJcode26 is printed to stdout
    global_symtable = build_global_symtable(root);
    generate_code(root, global_symtable);

    // 5. cleanup
    destroy_symt(global_symtable);
    ast_free(root);
    scanner_free();

    return 0;
}
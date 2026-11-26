/* Project: Compiler implementation for IFJ26 imperative language
 * File: main.c
 * Authors: Samuel Dinga (xdingas00), Marco Suga (xsugama00),
 *          Vilem Ucik (xucikvi00), Hana Vymazalova (xvymazh00)
 */

/* AI-Generated Segment (Gemini) / Prompt:
 * "Create comments based on these rules"
 */


#include <stdio.h>

#include "ast.h"
#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"
#include "symtable.h"

/**
 * @brief Entry point of the IFJ26 to IFJcode26 compiler.
 *        Reads source code from stdin, runs lexical, syntactic, and semantic
 *        analysis, and writes generated IFJcode26 code to stdout.
 * @return 0 on success, or the corresponding ErrorCode on failure.
 */
int main(void) {
    ASTNode *ast_root = NULL;
    Parser parser;

    scanner_init();
    parser_init(&parser, stdin);

    ErrorCode err = parse_program(&parser, &ast_root);
    if (err != ERR_NONE) {
        fprintf(stderr, "Compilation failed during parsing (error code %d).\n",
                err);
        ast_free(ast_root);
        parser_free(&parser);
        scanner_free();
        return (int)err;
    }

    err = semantic_check(ast_root);
    if (err != ERR_NONE) {
        fprintf(
            stderr,
            "Compilation failed during semantic analysis (error code %d).\n",
            err);
        destroy_symt(semantic_get_symtab());
        ast_free(ast_root);
        parser_free(&parser);
        scanner_free();
        return (int)err;
    }

    symtab_t global_symtab = semantic_get_symtab();
    generate_code(ast_root, global_symtab);

    destroy_symt(global_symtab);
    ast_free(ast_root);
    parser_free(&parser);
    scanner_free();

    return ERR_NONE;
}

// Marco Suga - xsugama00
// main.c - entry point of the IFJ26 compiler (connects scanner and parser)
//AI generated code
#include <stdio.h>

#include "ast.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"

#ifdef DEBUG_AST
// debug helper: prints the AST as an indented tree (compile with -DDEBUG_AST)
static void print_ast(const ASTNode *node, int depth) {
    if (node == NULL)
        return;

    fprintf(stderr, "%*s[%d] %s\n", depth * 2, "", (int)node->type,
            node->value != NULL ? node->value : "");

    for (size_t i = 0; i < node->children_count; i++)
        print_ast(node->children[i], depth + 1);
}
#endif

int main(void) {
    Parser parser;
    ASTNode *root = NULL;
    ErrorCode err;

    // 1. scanner must be initialised BEFORE the parser reads the first token
    scanner_init();

    // 2. parser reads tokens from stdin through next_token()
    parser_init(&parser, stdin);

    // 3. syntax analysis builds the AST
    err = parse_program(&parser, &root);

    parser_free(&parser);

    if (err != ERR_NONE) {
        fprintf(stderr, "Compilation failed, error code %d.\n", err);
        scanner_free();
        return err;
    }

#ifdef DEBUG_AST
    print_ast(root, 0);
#endif

    // 4. here the semantic analysis and code generation will be called
    //    (they take `root`, the code goes to stdout, errors to stderr)

    ast_free(root);
    scanner_free();

    return 0;
}
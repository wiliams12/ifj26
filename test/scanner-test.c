// Gemini - PRO, edits: xucikvi00
/*
prompt: I have the scanner done now, I also have a ifj26.txt file with test
input to test it out.

Could you please write a test script for me that would read the file with the
scanner till it finds the EOF?

It would preferably output it back to stdout so I can save it to a file

--------

scanner-test: File to output the tokens created by the scanner, reading from
stdin
*/

#include "../src/scanner.h"
#include <stdio.h>
#include <stdlib.h>

const char *get_token_name(enum token_type type) {
    switch (type) {
    case TOK_IDENTIFIER:
        return "TOK_IDENTIFIER";
    case TOK_LITERAL:
        return "TOK_LITERAL";
    case TOK_L_PARENTHESIS:
        return "TOK_L_PARENTHESIS";
    case TOK_R_PARENTHESIS:
        return "TOK_R_PARENTHESIS";
    case TOK_COLON:
        return "TOK_COLON";
    case TOK_COMMA:
        return "TOK_COMMA";
    case TOK_INDENT:
        return "TOK_INDENT";
    case TOK_DEDENT:
        return "TOK_DEDENT";
    case TOK_OPERATOR:
        return "TOK_OPERATOR";
    case TOK_ASSIGNMENT:
        return "TOK_ASSIGNMENT";
    case TOK_EOF:
        return "TOK_EOF";
    case TOK_NEWLINE:
        return "TOK_NEWLINE";
    case TOK_KW_DEF:
        return "TOK_KW_DEF";
    case TOK_KW_DO:
        return "TOK_KW_DO";
    case TOK_KW_DOUBLE:
        return "TOK_KW_DOUBLE";
    case TOK_KW_ELSE:
        return "TOK_KW_ELSE";
    case TOK_KW_IF:
        return "TOK_KW_IF";
    case TOK_KW_IMPORT:
        return "TOK_KW_IMPORT";
    case TOK_KW_INT:
        return "TOK_KW_INT";
    case TOK_KW_RETURN:
        return "TOK_KW_RETURN";
    case TOK_KW_STRING:
        return "TOK_KW_STRING";
    case TOK_KW_THEN:
        return "TOK_KW_THEN";
    case TOK_KW_UNIT:
        return "TOK_KW_UNIT";
    case TOK_KW_VAL:
        return "TOK_KW_VAL";
    case TOK_KW_VAR:
        return "TOK_KW_VAR";
    case TOK_KW_WHILE:
        return "TOK_KW_WHILE";
    case TOK_KW_BOOLEAN:
        return "TOK_KW_BOOLEAN";
    case TOK_KW_CASE:
        return "TOK_KW_CASE";
    case TOK_KW_CLASS:
        return "TOK_KW_CLASS";
    case TOK_KW_EXTENSION:
        return "TOK_KW_EXTENSION";
    case TOK_KW_FOR:
        return "TOK_KW_FOR";
    case TOK_KW_LIST:
        return "TOK_KW_LIST";
    case TOK_KW_MATCH:
        return "TOK_KW_MATCH";
    case TOK_KW_TYPE:
        return "TOK_KW_TYPE";
    case TOK_KW_UNDERSCORE:
        return "TOK_KW_UNDERSCORE";
    case TOK_PLUS:
        return "TOK_PLUS";
    case TOK_MINUS:
        return "TOK_MINUS";
    case TOK_MUL:
        return "TOK_MUL";
    case TOK_DIV:
        return "TOK_DIV";
    case TOK_ASSIGN:
        return "TOK_ASSIGN";
    case TOK_GREATER:
        return "TOK_GREATER";
    case TOK_LESS:
        return "TOK_LESS";
    case TOK_NOT:
        return "TOK_NOT";
    case TOK_EQ_EQ:
        return "TOK_EQ_EQ";
    case TOK_LESS_EQ:
        return "TOK_LESS_EQ";
    case TOK_GREATER_EQ:
        return "TOK_GREATER_EQ";
    case TOK_NOT_EQ:
        return "TOK_NOT_EQ";
    case TOK_DOT:
        return "TOK_DOT";
    case TOK_SEMICOLON:
        return "TOK_SEMICOLON";
    case TOK_ANNOTATION:
        return "TOK_ANNOTATION";
    default:
        return "UNKNOWN_TOKEN";
    }
}

static void print_source_file(FILE *input) {
    printf("--- Source ---\n");
    int ch;
    int line = 1;
    int at_line_start = 1;

    while ((ch = fgetc(input)) != EOF) {
        if (at_line_start) {
            printf("%3d | ", line++);
            at_line_start = 0;
        }
        putchar(ch);
        if (ch == '\n') {
            at_line_start = 1;
        }
    }

    if (!at_line_start) {
        putchar('\n');
    }
    printf("--- Tokens ---\n");
    rewind(input);
}

int scanner_test(void) {
    const char *test_files[] = {"./run_comment_after_header.ifj",
                                "./run_comments.ifj",
                                "./run_mutual_recursion_boolean.ifj"};
    const int num_files = sizeof(test_files) / sizeof(test_files[0]);

    for (int i = 0; i < num_files; i++) {
        FILE *input = fopen(test_files[i], "r");
        if (input == NULL) {
            fprintf(stderr, "Error: Could not open %s\n", test_files[i]);
            return 1;
        }

        printf("=== %s ===\n", test_files[i]);
        print_source_file(input);

        scanner_init();

        struct Token t;
        do {
            t = next_token(input);

            printf("Token: %-20s", get_token_name(t.type));

            if (t.value != NULL) {
                printf(" | Value: \"%s\"", t.value);

                free(t.value);
                t.value = NULL;
            }
            printf("\n");

        } while (t.type != TOK_EOF);

        scanner_free();
        fclose(input);
        printf("\n");
    }

    return 0;
}
// Vilém Učík - xucikvi00

/*
Scanner - iterates through the user input and chops it into individual tokens
which are later send to the parser

Note on implementation: The structure of token is not homogenous, the
presentation states that it is not always used outside of theory, thus we work
under the assumption that we may choose this implementation of the tokens as
well
*/

// define token structure

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stack.h"

enum token_type {
    TOK_IDENTIFIER,
    TOK_DATA_TYPE,
    TOK_KEYWORD,
    TOK_LITERAL,
    TOK_L_PARENTHESIS,
    TOK_R_PARENTHESIS,
    TOK_INDENT,
    TOK_DEDENT,
    TOK_OPERATOR,
    TOK_TERMINATOR,
    TOK_COMMA,
    TOK_ASSIGNMENT,
    TOK_EOF,
    TOK_KW_DEF,
    TOK_KW_DO,
    TOK_KW_DOUBLE,
    TOK_KW_ELSE,
    TOK_KW_IF,
    TOK_KW_IMPORT,
    TOK_KW_INT,
    TOK_KW_RETURN,
    TOK_KW_STRING,
    TOK_KW_THEN,
    TOK_KW_UNIT,
    TOK_KW_VAL,
    TOK_KW_VAR,
    TOK_KW_WHILE,
    TOK_KW_BOOLEAN,
    TOK_KW_CASE,
    TOK_KW_CLASS,
    TOK_KW_EXTENSION,
    TOK_KW_FOR,
    TOK_KW_LIST,
    TOK_KW_MATCH,
    TOK_KW_TYPE,
    TOK_KW_UNDERSCORE,
    TOK_PLUS,
    TOK_MINUS,
    TOK_MUL,
    TOK_DIV,
    TOK_ASSIGN,
    TOK_GREATER,
    TOK_LESS,
    TOK_NOT,
    TOK_EQ_EQ,
    TOK_LESS_EQ,
    TOK_GREATER_EQ,
    TOK_NOT_EQ
};

struct Token {
    enum token_type type;
    char *value;
    //! The free() responsibility falls upon the caller of the function
};

// Scanner states to manage longer sequences
enum scanner_state {
    STATE_START,
    STATE_IN_NUMBER,
    STATE_IN_FLOAT,
    STATE_IN_IDENTIFIER,
    STATE_IN_COMMENT,
    STATE_IN_STRING,
    STATE_IN_EXPONENT,
    STATE_IN_OPERATOR,
    STATE_IN_WHITESPACE,
};

// malloc helper

void store_value(char current, int capacity, int stored, char *value) {
    value[stored] = current;
    stored++;
    if (stored == capacity - 1) {
        capacity = capacity * 2;

        char *temp = realloc(value, capacity * sizeof(char));

        if (temp == NULL) {
            free(value);
            fprintf(stderr, "Internal error: Out of memory\n");
            exit(99);
        }

        value = temp;
    };
};

// return helper

struct Token return_value(char *value, int stored, enum token_type type,
                          bool parse_value) {
    struct Token t;
    t.type = type;
    if (parse_value) {
        value[stored] = '\0';
        t.value = value;
    } else {
        t.value = NULL; // to prevent other parts of code from reading
                        // garbage data
    }
    return t;
}

// is oprator helper
#define OPERATOR_COUNT 8

const char operators[OPERATOR_COUNT] = {'+', '-', '*', '/', '=', '>', '<', '!'};

bool is_operator(char current) {
    for (int i = 0; i < OPERATOR_COUNT; i++) {
        if (current == operators[i]) {
            return true;
        }
    }
    return false;
}

// keywords

#define KEYWORDS_LENGTH 22

const char *keywords[KEYWORDS_LENGTH] = {
    "def", "do",     "Double",  "else", "if",    "import",
    "Int", "return", "String",  "then", "Unit",  "val",
    "var", "while",  "Boolean", "case", "class", "extension",
    "for", "List",   "match",   "type"};

const enum token_type keyword_types[KEYWORDS_LENGTH] = {
    TOK_KW_DEF,    TOK_KW_DO,        TOK_KW_DOUBLE,  TOK_KW_ELSE,
    TOK_KW_IF,     TOK_KW_IMPORT,    TOK_KW_INT,     TOK_KW_RETURN,
    TOK_KW_STRING, TOK_KW_THEN,      TOK_KW_UNIT,    TOK_KW_VAL,
    TOK_KW_VAR,    TOK_KW_WHILE,     TOK_KW_BOOLEAN, TOK_KW_CASE,
    TOK_KW_CLASS,  TOK_KW_EXTENSION, TOK_KW_FOR,     TOK_KW_LIST,
    TOK_KW_MATCH,  TOK_KW_TYPE};

// scanner methods

static IntStack indent_stack;

void scanner_init() {
    stack_init(&indent_stack, 10);
    stack_push(&indent_stack, 0);
}

// input = stdin
// current_indent_level = a pointer to the previous level of indent
struct Token next_token(FILE *input, int *current_indent_level) {
    enum scanner_state current_state = STATE_START;

    int whitespaces = 0;

    // values are stored in a dynamic array
    char *value =
        malloc(5 * sizeof(char)); // the first 4 chars are preallocated (+ \n)
    int capacity = 4;
    int stored = 0;
    // ---------------

    while (true) {
        char current = fgetc(input);

        switch (current_state) {
        case STATE_START:
            // return when the end of file had been reached before anything else
            // is evaluated
            if (current == EOF) {
                return return_value(value, stored, TOK_EOF, false);
            }
            // ---------------------------
            else if (isalpha(current) || current == '_') {
                current_state = STATE_IN_IDENTIFIER;
            } else if (isdigit(current)) {
                current_state = STATE_IN_NUMBER;
            } else if (current == '/') {
                current_state = STATE_IN_COMMENT;
            } else if (current == '(') {
                return return_value(NULL, stored, TOK_L_PARENTHESIS, false);
            } else if (current == ')') {
                return return_value(NULL, stored, TOK_R_PARENTHESIS, false);
            } else if (current == '"') {
                current_state = STATE_IN_STRING;
            } else if (is_operator(current)) {
                current_state = STATE_IN_OPERATOR;
            } else if (current == ".") {
                // the specification states that .2 is a valid float - the '.'
                // is not used elsewhere so the jump straight to float is valid
                current_state = STATE_IN_FLOAT;
            } else if (current == '\n') {
                current_state = STATE_IN_WHITESPACE;
            } else if (current == ' ') {
                continue;
            } else {
                fprintf(stderr, "Lexical error: Unexpected character.\n");
                exit(1);
            }

            store_value(current, capacity, stored, value);

            break;

        case STATE_IN_OPERATOR:
            if (current == '=') {
                // the operators of the length larger than 1 always end with '='
                switch (value[stored - 1]) {
                case '=':
                    return return_value(value, stored, TOK_EQ_EQ, false);
                case '<':
                    return return_value(value, stored, TOK_LESS_EQ, false);
                case '>':
                    return return_value(value, stored, TOK_GREATER_EQ, false);
                case '!':
                    return return_value(value, stored, TOK_NOT_EQ, false);
                default:
                    break; // Fall through to single-char check if it doesn't
                           // match
                }
            }

            ungetc(current, input);

            switch (value[stored - 1]) {
            case '+':
                return return_value(value, stored, TOK_PLUS, false);
            case '-':
                return return_value(value, stored, TOK_MINUS, false);
            case '*':
                return return_value(value, stored, TOK_MUL, false);
            case '/':
                return return_value(value, stored, TOK_DIV, false);
            case '=':
                return return_value(value, stored, TOK_ASSIGN, false);
            case '>':
                return return_value(value, stored, TOK_GREATER, false);
            case '<':
                return return_value(value, stored, TOK_LESS, false);
            case '!':
                // '!' alone is not supported
                fprintf(stderr, "Lexical error: Unexpected character.\n");
                exit(1);
            default:
                // this should never execute
                fprintf(stderr, "Internal error: unexpected state reached.\n");
                exit(99);
            }
            break;

        case STATE_IN_NUMBER:
            if (isdigit(current) ||
                (current == '_' && value[stored - 1] != '_')) {
                store_value(current, capacity, stored, value);
                continue;
            } else {
                if (current == '.') {
                    current_state = STATE_IN_FLOAT;
                    store_value(current, capacity, stored, value);
                    continue;
                } else if (current == 'e' || current == 'E') {
                    current_state = STATE_IN_EXPONENT;
                    store_value(current, capacity, stored, value);
                    continue;
                }
                if (value[stored - 1] == '_') {
                    fprintf(stderr, "Lexical error: Unexpected character.\n");
                    exit(1);
                }

                ungetc(current, input);
                return return_value(value, stored, TOK_LITERAL, true);
            }
            break;

        case STATE_IN_FLOAT:
            if (isdigit(current) ||
                (current == '_' && value[stored - 1] != '_')) {
                store_value(current, capacity, stored, value);
                continue;
            } else {
                if (current == 'e' || current == 'E') {
                    current_state = STATE_IN_EXPONENT;
                    store_value(current, capacity, stored, value);
                    continue;
                }
                if (value[stored - 1] == '_' || value[stored - 1] == '.') {
                    fprintf(stderr, "Lexical error: Unexpected character.\n");
                    exit(1);
                }

                ungetc(current, input);
                return return_value(value, stored, TOK_LITERAL, true);
            }
        case STATE_IN_EXPONENT:
            if (isdigit(current) ||
                (current == '_' && isdigit(value[stored - 1]))) {
                store_value(current, capacity, stored, value);
                continue;
            } else if ((current == '+' || current == '-') &&
                       (value[stored - 1] == 'e' || value[stored - 1] == 'E')) {
                store_value(current, capacity, stored, value);
                continue;
            } else {
                if (!isdigit(value[stored - 1])) {
                    fprintf(stderr, "Lexical error: Unexpected character.\n");
                    exit(1);
                }
                ungetc(current, input);
                return return_value(value, stored, TOK_LITERAL, true);
            }
            break;

        case STATE_IN_IDENTIFIER:
            if (isalpha(current) || isalpha(current) || current == '_') {
                store_value(current, capacity, stored, value);
                continue;
            } else {
                // end of the identifier

                // compare with keywords
                for (int i = 0; i < KEYWORDS_LENGTH; i++) {
                    if (strcmp(value, keywords[i]) == 0) {
                        return return_value(NULL, stored, keyword_types[i],
                                            false);
                    }
                }

                if (value[stored - 1] == '_' && stored == 1) {
                    // it is returned by the scanner, the parser will decide
                    // whether to use it (whether the extension is implemented
                    // is not dependent on the scanner)
                    return return_value(NULL, stored, TOK_KW_UNDERSCORE, false);
                }

                ungetc(current, input);
                return return_value(value, stored, TOK_IDENTIFIER, true);
            }
            break;
        case STATE_IN_WHITESPACE:
            break;
            /*
            Indent stack - push when greater, pop when smaller (for each pop,
            one DEDENT). If value not on the stack, throw an error
            */
        case STATE_IN_COMMENT:
            break;
        case STATE_IN_STRING:
            break;

        default:
            break;
        }
    }
}
// TODO: implement the rest of the states

// TODO: Test out with the dummy file

// TODO: Consume all whitespaces except indents!!

// TODO: Indentation stack

// TODO: Free value if not needed

// TODO: Semicolon for optional types

// TODO: handle , in lists etc. (probably just a token)

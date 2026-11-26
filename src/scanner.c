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

#include "error.h"
#include "scanner.h"
#include "scanner_stack.h"

// Scanner states to manage longer sequences
enum scanner_state {
    STATE_START,
    STATE_IN_NUMBER,
    STATE_IN_FLOAT,
    STATE_DOT_OR_FLOAT,
    STATE_IN_IDENTIFIER,
    STATE_IN_STRING,
    STATE_IN_STRING_MULTILINE,
    STATE_IN_EXPONENT,
    STATE_IN_OPERATOR,
    STATE_IN_WHITESPACE,
    STATE_IN_COMMENT,
    STATE_IN_COMMENT_MULTILINE,
    STATE_IN_STRING_TRANSITION,
    STATE_IN_STRING_ESCAPE,
    STATE_IN_COMMENT_OPEN,
    STATE_IN_COMMENT_CLOSE,
    STATE_IN_MULTILINE_STRING_END,
    STATE_IN_MULTILINE_STRING_END_TERMINATE,
};

// malloc helper

void store_value(char current, int *capacity, int *stored, char **value) {
    (*value)[*stored] = current;
    (*stored)++;
    if (*stored == *capacity - 1) {
        *capacity = *capacity * 2;
        char *temp = realloc(*value, *capacity * sizeof(char));
        if (temp == NULL) {
            free(*value);
            error_exit("Internal error: Out of memory", ERR_INTERNAL, __LINE__);
        }
        *value = temp;
    }
}

// return helper

struct Token return_value(char *value, int stored, enum token_type type,
                          bool parse_value) {
    struct Token t;
    t.type = type;
    if (parse_value) {
        value[stored] = '\0';
        t.value = value;
    } else {
        free(value);
        t.value = NULL; // to prevent other parts of code from reading
                        // garbage data
    }
    return t;
}

// is oprator helper
#define OPERATOR_COUNT 11

const char operators[OPERATOR_COUNT] = {'+', '-', '*', '/', '=', '>',
                                        '<', '!', '&', '|', '<'};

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
static int whitespaces = 0;
static int comment_level = 0;
static bool dedent_processed = true;
static bool newline_in_block_comment = false;
static bool comment_started_at_line_start = false;

void scanner_init(void) {
    stack_init(&indent_stack, 10);
    stack_push(&indent_stack, 0);
    whitespaces = 0;
    comment_level = 0;
    dedent_processed = true;
    newline_in_block_comment = false;
    comment_started_at_line_start = false;
}

void scanner_free(void) {
    stack_free(&indent_stack);
}

// input = stdin
struct Token next_token(FILE *input) {
    enum scanner_state current_state = STATE_START;

    // needs to be static so DEDENT works
    static int whitespaces = 0;
    static int comment_level = 0;
    static bool dedent_processed = true;
    static bool newline_in_block_comment = false;

    // values are stored in a dynamic array
    char *value =
        malloc(5 * sizeof(char)); // the first 4 chars are preallocated (+ \n)
    int capacity = 4;
    int stored = 0;
    // ---------------

    while (true) {
        int current = fgetc(input);

        if (!dedent_processed) {
            current_state = STATE_IN_WHITESPACE;
        }

        switch (current_state) {
        case STATE_START:
            // return when the end of file had been reached before anything else
            // is evaluated
            if (current == EOF) {
                if (indent_stack.sum > 0) {
                    int _;
                    stack_pop(&indent_stack, &_);
                    return return_value(value, stored, TOK_DEDENT, false);
                }
                return return_value(value, stored, TOK_EOF, false);
            } else if (current == '\n') {
                dedent_processed = false;
                whitespaces = 0;
                return return_value(value, stored, TOK_NEWLINE, false);
            }
            // ---------------------------
            // special characters that are never part of another token (except
            // strings)
            else if (current == ':') {
                return return_value(value, stored, TOK_COLON, false);
            } else if (current == ',') {
                return return_value(value, stored, TOK_COMMA, false);
            } else if (current == ';') {
                return return_value(value, stored, TOK_SEMICOLON, false);
            } else if (current == '(') {
                return return_value(value, stored, TOK_L_PARENTHESIS, false);
            } else if (current == ')') {
                return return_value(value, stored, TOK_R_PARENTHESIS, false);
            }
            // ---------------------------
            else if (isalpha(current) || current == '_') {
                current_state = STATE_IN_IDENTIFIER;
            } else if (isdigit(current)) {
                current_state = STATE_IN_NUMBER;
            } else if (current == '"') {
                current_state = STATE_IN_STRING;
                continue;
            } else if (is_operator(current)) {
                current_state = STATE_IN_OPERATOR;
            } else if (current == '.') {
                // the specification states that .2 is a valid float - the '.'
                // is not used elsewhere so the jump straight to float is valid
                current_state = STATE_DOT_OR_FLOAT;
            } else if (current == '@') {
                return return_value(value, stored, TOK_ANNOTATION, false);
            } else if (current == ' ') {
                continue;
            } else {
                error_exit("Lexical error: Unexpected character", ERR_LEX,
                           __LINE__);
            }

            store_value(current, &capacity, &stored, &value);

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

            if (value[stored - 1] == '/') {
                if (current == '/') {
                    current_state = STATE_IN_COMMENT;
                    continue;
                } else if (current == '*') {
                    current_state = STATE_IN_COMMENT_MULTILINE;
                    comment_level++;
                    continue;
                }
            } else if (value[stored - 1] == '|') {
                if (current == '|') {
                    return return_value(value, stored, TOK_OR, false);
                }

            } else if (value[stored - 1] == '&') {
                if (current == '&') {
                    return return_value(value, stored, TOK_AND, false);
                }
            } else if (value[stored - 1] == '<') {
                if (current == '-') {
                    return return_value(value, stored, TOK_LEFT_ARROW, false);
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
                return return_value(value, stored, TOK_NOT, false);
            case '|':
                error_exit("Lexical error: '|' not supported on its own",
                           ERR_LEX, __LINE__);
            case '&':
                error_exit("Lexical error: '&' not supported on its own",
                           ERR_LEX, __LINE__);
            default:
                // this should never execute
                error_exit("Internal error: unexpected state reached",
                           ERR_INTERNAL, __LINE__);
            }
            break;

        case STATE_IN_NUMBER:
            if (isdigit(current)) {
                store_value(current, &capacity, &stored, &value);
                continue;
            } else if (current == '_') {
                if (value[stored - 1] == '_') {
                    error_exit("Lexical error: Consecutive underscores",
                               ERR_LEX, __LINE__);
                }
                store_value(current, &capacity, &stored, &value);
                continue;
            } else {
                if (value[stored - 1] == '_') {
                    error_exit("Lexical error: Unexpected character", ERR_LEX,
                               __LINE__);
                }

                if (current == '.') {
                    current_state = STATE_IN_FLOAT;
                    store_value(current, &capacity, &stored, &value);
                    continue;
                }

                if (current == 'e' || current == 'E') {
                    current_state = STATE_IN_EXPONENT;
                    store_value(current, &capacity, &stored, &value);
                    continue;
                }

                if (current == 'd' || current == 'D') {
                    store_value(current, &capacity, &stored, &value);
                    return return_value(value, stored, TOK_LITERAL, true);
                }

                ungetc(current, input);
                return return_value(value, stored, TOK_LITERAL, true);
            }
            break;

        case STATE_IN_EXPONENT:
            if (isdigit(current)) {
                store_value(current, &capacity, &stored, &value);
                continue;
            } else if (current == '_') {
                if (!isdigit(value[stored - 1])) {
                    error_exit("Lexical error: Underscore in exponent must "
                               "follow a digit",
                               ERR_LEX, __LINE__);
                }
                store_value(current, &capacity, &stored, &value);
                continue;
            } else if ((current == '+' || current == '-') &&
                       (value[stored - 1] == 'e' || value[stored - 1] == 'E')) {
                store_value(current, &capacity, &stored, &value);
                continue;
            } else {
                if (!isdigit(value[stored - 1])) {
                    error_exit("Lexical error: Exponent must contain and end "
                               "with a digit",
                               ERR_LEX, __LINE__);
                }

                if (current == 'd' || current == 'D') {
                    store_value(current, &capacity, &stored, &value);
                    return return_value(value, stored, TOK_LITERAL, true);
                }

                ungetc(current, input);
                return return_value(value, stored, TOK_LITERAL, true);
            }
            break;

        case STATE_DOT_OR_FLOAT:
            if (isdigit(current)) {
                current_state = STATE_IN_FLOAT;
                store_value(current, &capacity, &stored, &value);
                continue;
            } else {
                ungetc(current, input);
                return return_value(value, stored, TOK_DOT, false);
            }
            continue;

        case STATE_IN_FLOAT:
            if (isdigit(current)) {
                store_value(current, &capacity, &stored, &value);
                continue;
            } else if (current == '_') {
                if (value[stored - 1] == '.') {
                    error_exit("Lexical error: Underscore cannot immediately "
                               "follow a decimal point",
                               ERR_LEX, __LINE__);
                }
                if (value[stored - 1] == '_') {
                    error_exit("Lexical error: Consecutive underscores",
                               ERR_LEX, __LINE__);
                }

                store_value(current, &capacity, &stored, &value);
                continue;
            } else {
                if (value[stored - 1] == '_' || value[stored - 1] == '.') {
                    error_exit("Lexical error: Unexpected character", ERR_LEX,
                               __LINE__);
                }

                if (current == 'e' || current == 'E') {
                    current_state = STATE_IN_EXPONENT;
                    store_value(current, &capacity, &stored, &value);
                    continue;
                }

                if (current == 'd' || current == 'D') {
                    store_value(current, &capacity, &stored, &value);
                    return return_value(value, stored, TOK_LITERAL, true);
                }

                ungetc(current, input);
                return return_value(value, stored, TOK_LITERAL, true);
            }

        case STATE_IN_IDENTIFIER:
            if (isalpha(current) || isdigit(current) || current == '_') {
                store_value(current, &capacity, &stored, &value);
                continue;
            } else {
                // end of the identifier

                ungetc(current, input);

                // compare with keywords
                store_value('\0', &capacity, &stored, &value);
                for (int i = 0; i < KEYWORDS_LENGTH; i++) {
                    if (strcmp(value, keywords[i]) == 0) {
                        return return_value(value, stored, keyword_types[i],
                                            false);
                    }
                }

                if (value[stored - 1] == '_' && stored == 1) {
                    // it is returned by the scanner, the parser will decide
                    // whether to use it (whether the extension is implemented
                    // is not dependent on the scanner)
                    return return_value(value, stored, TOK_KW_UNDERSCORE,
                                        false);
                }

                return return_value(value, stored, TOK_IDENTIFIER, true);
            }
            break;
        case STATE_IN_WHITESPACE:

            /*
            Indent stack - push when greater, pop when smaller (for each pop,
            one DEDENT). If value not on the stack, throw an error

            reached only when the previous character had been '\n'
            */

            if (current == '\t') {
                error_exit("Lexical error: Tab used for indentation", ERR_LEX,
                           __LINE__);
            }

            if (current == ' ') {
                whitespaces++;
                continue;
            } else if (current == '\n') {
                whitespaces = 0;
                continue;
            }

            bool is_comment = false;
            if (current == '/') {
                int next_char = fgetc(input);
                ungetc(next_char, input);
                if (next_char == '/' || next_char == '*') {
                    is_comment = true;
                }
            }

            if (is_comment) {
                dedent_processed = true;
                comment_started_at_line_start = true;
                current_state =
                    STATE_IN_OPERATOR; // handles both operator and comment
                store_value('/', &capacity, &stored, &value);
                continue;
            } else {
                comment_started_at_line_start = false;
                if (whitespaces == indent_stack.sum) {
                    current_state = STATE_START;
                    dedent_processed = true;
                    ungetc(current, input);
                    continue;
                } else if (whitespaces > indent_stack.sum) {
                    stack_push(&indent_stack, whitespaces - indent_stack.sum);
                    ungetc(current, input);
                    return return_value(value, stored, TOK_INDENT, false);
                } else { // whitespaces < indent_stack.sum
                    int diff = indent_stack.sum - whitespaces;
                    int stack_top;
                    stack_top_value(&indent_stack, &stack_top);

                    if (stack_top <= diff) {
                        int _;
                        stack_pop(&indent_stack, &_);
                        dedent_processed = false;
                        ungetc(current, input);
                        return return_value(value, stored, TOK_DEDENT, false);
                    } else {
                        error_exit("Lexical error: Invalid indexing", ERR_LEX,
                                   __LINE__);
                    }
                }
            }
            break;

        case STATE_IN_COMMENT:
            if (current == EOF) {
                comment_started_at_line_start = false;
                if (indent_stack.sum > 0) {
                    int _;
                    stack_pop(&indent_stack, &_);
                    return return_value(value, stored, TOK_DEDENT, false);
                }
                return return_value(value, stored, TOK_EOF, false);
            }
            if (current == '\n') {
                whitespaces = 0;
                stored = 0;
                if (comment_started_at_line_start) {
                    comment_started_at_line_start = false;
                    dedent_processed = false;
                    current_state = STATE_IN_WHITESPACE;
                    continue;
                }
                dedent_processed = false;
                return return_value(value, stored, TOK_NEWLINE, false);
            } else {
                continue;
            }

        case STATE_IN_COMMENT_MULTILINE:
            if (current == EOF) {
                error_exit(
                    "Lexical error: Multiline comment has not been enclosed",
                    ERR_LEX, __LINE__);
            }
            if (current == '\n') {
                newline_in_block_comment = true;
                whitespaces = 0;
            } else if (current == '/') {
                current_state = STATE_IN_COMMENT_OPEN;
            } else if (current == '*') {
                current_state = STATE_IN_COMMENT_CLOSE;
            }
            continue;

        case STATE_IN_COMMENT_OPEN:
            if (current == EOF) {
                error_exit(
                    "Lexical error: Multiline comment has not been enclosed",
                    ERR_LEX, __LINE__);
            }
            if (current == '*') {
                comment_level++;
                current_state = STATE_IN_COMMENT_MULTILINE;
            } else if (current == '\n') {
                newline_in_block_comment = true;
                whitespaces = 0;
                current_state = STATE_IN_COMMENT_MULTILINE;
            } else if (current != '/') {
                current_state = STATE_IN_COMMENT_MULTILINE;
            }
            continue;

        case STATE_IN_COMMENT_CLOSE:
            if (current == EOF) {
                error_exit(
                    "Lexical error: Multiline comment has not been enclosed",
                    ERR_LEX, __LINE__);
            }
            if (current == '/') {
                comment_level--;
                if (comment_level == 0) {
                    stored = 0;
                    bool had_newline = newline_in_block_comment;
                    bool at_start = comment_started_at_line_start;
                    newline_in_block_comment = false;
                    comment_started_at_line_start = false;

                    if (at_start) {

                        dedent_processed = false;
                        current_state = STATE_IN_WHITESPACE;
                    } else if (had_newline) {
                        dedent_processed = false;
                        whitespaces = 0;
                        return return_value(value, stored, TOK_NEWLINE, false);
                    } else {
                        current_state = STATE_START;
                    }
                } else {
                    current_state = STATE_IN_COMMENT_MULTILINE;
                }
            } else if (current == '\n') {
                newline_in_block_comment = true;
                whitespaces = 0;
                current_state = STATE_IN_COMMENT_MULTILINE;
            } else if (current != '*') {
                current_state = STATE_IN_COMMENT_MULTILINE;
            }
            continue;

        case STATE_IN_STRING:
            //  regular
            if (current == EOF) {
                error_exit("Lexical error: String has not been enclosed",
                           ERR_LEX, __LINE__);
            } else if (current == '\n') {
                error_exit("Lexical error: Newline character not supported in "
                           "a string",
                           ERR_LEX, __LINE__);
            } else if (current == '\\') {
                current_state = STATE_IN_STRING_ESCAPE;
                continue;
            } else if (current == '"') {
                // if nothing is stored, it is either a multiline string or
                // an empty string
                if (stored == 0) {
                    current_state = STATE_IN_STRING_TRANSITION;
                    continue;
                } else {
                    return return_value(value, stored, TOK_LITERAL, true);
                }
            }

            store_value(current, &capacity, &stored, &value);
            continue;

        case STATE_IN_STRING_ESCAPE:
            switch (current) {
            case '\\':
                store_value('\\', &capacity, &stored, &value);
                break;
            case '"':
                store_value('\"', &capacity, &stored, &value);
                break;
            case 'n':
                store_value('\n', &capacity, &stored, &value);
                break;
            case 'r':
                store_value('\r', &capacity, &stored, &value);
                break;
            case 't':
                store_value('\t', &capacity, &stored, &value);
                break;
            default:
                error_exit("Lexical error: Escape sequence not supported",
                           ERR_LEX, __LINE__);
            }
            current_state = STATE_IN_STRING;
            continue;

        case STATE_IN_STRING_TRANSITION:
            if (current == '"') {
                current_state = STATE_IN_STRING_MULTILINE;
                continue;
            } else {
                ungetc(current, input);
                return return_value(value, stored, TOK_LITERAL, true);
            }
        case STATE_IN_STRING_MULTILINE:
            if (current == EOF) {
                error_exit(
                    "Lexical error: Multiline string has not been enclosed",
                    ERR_LEX, __LINE__);
            } else if (current == '"') {
                current_state = STATE_IN_MULTILINE_STRING_END;
                continue;
            }

            store_value(current, &capacity, &stored, &value);
            continue;

        case STATE_IN_MULTILINE_STRING_END:
            if (current == EOF) {
                error_exit(
                    "Lexical error: Multiline string has not been enclosed",
                    ERR_LEX, __LINE__);
            } else if (current == '"') {
                current_state = STATE_IN_MULTILINE_STRING_END_TERMINATE;
            } else {
                store_value('"', &capacity, &stored, &value);
                store_value(current, &capacity, &stored, &value);
                current_state = STATE_IN_STRING_MULTILINE;
            }
            continue;

        case STATE_IN_MULTILINE_STRING_END_TERMINATE:
            if (current == EOF) {
                error_exit(
                    "Lexical error: Multiline string has not been enclosed",
                    ERR_LEX, __LINE__);
            } else if (current == '"') {
                return return_value(value, stored, TOK_LITERAL, true);
            } else {
                store_value('"', &capacity, &stored, &value);
                store_value('"', &capacity, &stored, &value);
                store_value(current, &capacity, &stored, &value);
                current_state = STATE_IN_STRING_MULTILINE;
            }
            continue;

        default:
            error_exit("Internal error: Invalid state reached", ERR_INTERNAL,
                       __LINE__);
        }
    }
}
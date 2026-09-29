// Vilém Učík - xucikvi00

/*
Scanner - iterates through the user input and chops it into individual tokens
which are later send to the parser
*/

// define token structure

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
};

enum keyword_type { KW_DEF, KW_IF, KW_THEN, KW_ELSE, KW_WHILE, KW_RETURN };

enum operator_type {
    OP_PLUS,
    OP_MINUS,
    OP_MULTIPLY,
    OP_DIVIDE,
    OP_EQUAL,
    OP_LESS_THAN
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
    STATE_IN_INDENT,
    STATE_IN_COMMENT,
    STATE_IN_STRING,
    STATE_IN_UNIT,
    STATE_IN_EXPONENT,
    STATE_IN_OPERATOR,
    // TODO: Add one for operators and for negative numbers (need to distinguish
    // between a '-' and a negative number)

    //! Negative don't have to have a new state, the NUMBER one can be used!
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
            exit(99); // interní chyba překladače neovlivněná vstupním
                      // programem (např. chyba alokace paměti).
        }

        value = temp; // Safe to assign now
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

bool is_operator(char current) {
    return false;
    // TODO: finish
}

// keywords

const char *keywords[22] = {
    "def", "do", "Double", "else", "if", "import", "Int", "return", "String",
    "then", "Unit", "val", "var", "while",

    // extension keywords
    "Boolean", "case", "class", "extension", "for", "List", "match", "type"};

// scanner methods

/*
The scanner doesn't handle whitespaces. In a lot of situations, the identifiers
or numbers might not end with a whitespace. It is much more cleaner to include
this check in the parser.
*/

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
                return_value(value, stored, TOK_EOF, false);
            }
            // ---------------------------
            else if (current == ' ') {
                current_state = STATE_IN_INDENT;
            } else if (isalpha(current) || current == '_') {
                current_state = STATE_IN_IDENTIFIER;
            } else if (isdigit(current)) {
                current_state = STATE_IN_NUMBER;
            } else if (current == '/') {
                current_state = STATE_IN_COMMENT;
            } else if (current == '(') {
                current_state = STATE_IN_UNIT;
            } else if (current == '"') {
                current_state = STATE_IN_STRING;
            } else if (is_operator(current)) {
                current_state = STATE_IN_OPERATOR;
            } else {
                fprintf(stderr, "Lexical error: Unexpected character.\n");
                exit(1);
            }

            store_value(current, capacity, stored, value);

            break;

        case STATE_IN_OPERATOR:
            if (isdigit(current) && value[stored - 1] == '-') {
                // if the '-' continues with a digit, the finite-state machine
                // moves to the NUMBER state
                current_state = STATE_IN_NUMBER;
                store_value(current, capacity, stored, value);
                continue;
            }

            // TODO: add the rest of the operators!

            break;

            // TODO: handle '_' at the end of numbers! also before the exponent
            // TODO: or the dot!!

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

                return return_value(value, stored, TOK_LITERAL, true);
            }
        case STATE_IN_EXPONENT:
            if (isdigit(current) ||
                (current == '_' && (value[stored - 1] != '_') ||
                 isdigit(value[stored - 1]))) {
                store_value(current, capacity, stored, value);
                continue;
            } else {
                return return_value(value, stored, TOK_LITERAL, true);
            }

        case STATE_IN_IDENTIFIER:
            if (isalpha(current) || isalpha(current) || current == '_') {

                store_value(current, capacity, stored, value);
                continue;
            } else {
                // end of the identifier

                // compare with keywords
                for (int i = 0; i < 22; i++) {
                    if (strcmp(value, keywords[i]) == 0) {
                        return return_value(value, stored, TOK_KEYWORD, true);
                    }
                }

                return return_value(value, stored, TOK_IDENTIFIER, true);
            }
            // '_' cannot be an identifier!
            break;
        case STATE_IN_INDENT:
            break;
        case STATE_IN_COMMENT:
            break;
        case STATE_IN_STRING:
            break;
        case STATE_IN_UNIT:
            break;

        default:
            break;
        }
    }
}

// TODO: FIX _ in nubmers
// - add negative numbers
// - implement the rest of the states

// TODO: Test out with the dummy file

int main(void) {
    ;
}
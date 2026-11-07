// Vilém Učík - xucikvi00
// scanner.h

#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>

enum token_type {
    TOK_NEWLINE,
    TOK_IDENTIFIER,
    TOK_DATA_TYPE,
    TOK_KEYWORD,
    TOK_LITERAL,
    TOK_L_PARENTHESIS,
    TOK_R_PARENTHESIS,
    TOK_COLON,
    TOK_SEMICOLON,
    TOK_COMMA,
    TOK_INDENT,
    TOK_DEDENT,
    TOK_OPERATOR,
    TOK_TERMINATOR,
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
    TOK_NOT_EQ,
    TOK_DOT,
    TOK_ANNOTATION
};

struct Token {
    enum token_type type;
    char *value;
    //! The free() responsibility falls upon the caller of the function
};

/**
 * @brief Initializes the scanner and its internal structures (e.g., indent
 * stack).
 */
void scanner_init(void);

/**
 * @brief Frees resources internally allocated by the scanner.
 */
void scanner_free(void);

/**
 * @brief Reads and evaluates the next token from the input stream.
 *
 * @param input Pointer to the input file stream.
 * @return struct Token containing the token type and optionally its parsed
 * string value.
 */
struct Token next_token(FILE *input);

#endif // SCANNER_H
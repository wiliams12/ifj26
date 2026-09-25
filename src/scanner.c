// Vilém Učík - xucikvi00

// define token structure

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
    union {
        int int_value;
        double double_value;
        char *string_value;
        enum enum_value;
        enum keyword_type keyword_value;
        enum operator_type operator_value;
    } value;
};

// 1. Iterate everything and mark words -- check them for keaywords, otherwise
// send as values
// 2. somehow manage whitespaces so it is send correctly (send every whitespace
// I guess and then also use them for ending words)
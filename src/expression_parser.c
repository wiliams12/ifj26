// Marco Suga - xsugama00
#include <stdlib.h>
#include <string.h>

#include "error.h"
#include "expression_parser.h"
#include "ast.h"

// Operator precedence levels.
// Higher value means higher precedence.
#define PREC_OR 1
#define PREC_AND 2
#define PREC_EQUALITY 3
#define PREC_RELATIONAL 4
#define PREC_ADDITIVE 5
#define PREC_MULTIPLICATIVE 6
#define PREC_UNARY 7

// Private function declarations
static ErrorCode parse_term(Parser *parser, ASTNode **node);
static ErrorCode parse_prefix(Parser *parser, ASTNode **node);
static ErrorCode parse_expression_precedence(Parser *parser, ASTNode **node, int min_precedence);

static int get_operator_precedence(enum token_type type);
static bool is_relational_operator(enum token_type type);
static bool is_non_associative_operator(enum token_type type);
static const char *get_operator_name(enum token_type type);


// Parses a basic expression term and chained member accesses
static ErrorCode parse_term(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *term = NULL;
    ASTNode *member = NULL;
    const char *member_name;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    if (parser_check(parser, TOK_KW_IF)) {
        err = parse_if(parser, &term);
        if (err != ERR_NONE)
            goto cleanup;
    }
    else if (parser_check(parser, TOK_LITERAL) ||
             (parser_check(parser, TOK_KW_BOOLEAN) &&
              parser->current_token.value != NULL &&
              (strcmp(parser->current_token.value, "true") == 0 ||
               strcmp(parser->current_token.value, "false") == 0))) {

        if (parser->current_token.value == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        term = ast_create(AST_LITERAL, parser->current_token.value);
        if (term == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;
    }
    else if (parser_check(parser, TOK_IDENTIFIER)) {
        const struct Token *lookahead = parser_peek(parser);

        if (lookahead == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        if (lookahead->type == TOK_L_PARENTHESIS) {
            err = parse_function_call(parser, &term);
            if (err != ERR_NONE)
                goto cleanup;
        } else {
            if (parser->current_token.value == NULL) {
                err = ERR_INTERNAL;
                goto cleanup;
            }

            term = ast_create(AST_IDENTIFIER, parser->current_token.value);
            if (term == NULL) {
                err = ERR_INTERNAL;
                goto cleanup;
            }

            err = parser_advance(parser);
            if (err != ERR_NONE)
                goto cleanup;
        }
    }
    else if (parser_check(parser, TOK_L_PARENTHESIS)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        if (parser_check(parser, TOK_R_PARENTHESIS)) {
            term = ast_create(AST_LITERAL, NULL);
            if (term == NULL) {
                err = ERR_INTERNAL;
                goto cleanup;
            }

            err = parser_advance(parser);
            if (err != ERR_NONE)
                goto cleanup;
        } else {
            err = parse_expression(parser, &term);
            if (err != ERR_NONE)
                goto cleanup;

            err = parser_expect(parser, TOK_R_PARENTHESIS);
            if (err != ERR_NONE)
                goto cleanup;
        }
    }
    else {
        return ERR_SYNTAX;
    }

    while (parser_check(parser, TOK_DOT)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        if (!parser_check(parser, TOK_IDENTIFIER)) {
            err = ERR_SYNTAX;
            goto cleanup;
        }

        if (parser->current_token.value == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        member_name = parser->current_token.value;

        member = ast_create(AST_MEMBER_ACCESS, member_name);
        if (member == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        err = ast_add_child(member, term);
        if (err != ERR_NONE)
            goto cleanup;

        term = NULL;
        term = member;
        member = NULL;
    }

    *node = term;
    return ERR_NONE;

cleanup:
    ast_free(term);
    ast_free(member);
    return err;
}



// Returns the precedence of a binary operator.
// Returns 0 if the token is not a binary operator.
static int get_operator_precedence(enum token_type type) {
    switch (type) {
    case TOK_EQ_EQ:
    case TOK_NOT_EQ:
        return PREC_EQUALITY;

    case TOK_LESS:
    case TOK_LESS_EQ:
    case TOK_GREATER:
    case TOK_GREATER_EQ:
        return PREC_RELATIONAL;

    case TOK_PLUS:
    case TOK_MINUS:
        return PREC_ADDITIVE;

    case TOK_MUL:
    case TOK_DIV:
        return PREC_MULTIPLICATIVE;
    
    case TOK_OR:
        return PREC_OR;

    case TOK_AND:
        return PREC_AND;

    default:
        return 0;
    }
}

// Checks whether an operator is relational.
static bool is_relational_operator(enum token_type type) {
    return type == TOK_LESS || type == TOK_LESS_EQ || type == TOK_GREATER ||
           type == TOK_GREATER_EQ;
}

// Checks whether an operator is non-associative.
static bool is_non_associative_operator(enum token_type type) {
    return is_relational_operator(type) || type == TOK_EQ_EQ ||
           type == TOK_NOT_EQ;
}

// Returns the textual representation of an operator.
static const char *get_operator_name(enum token_type type) {
    switch (type) {
    case TOK_PLUS:
        return "+";

    case TOK_MINUS:
        return "-";

    case TOK_MUL:
        return "*";

    case TOK_DIV:
        return "/";

    case TOK_LESS:
        return "<";

    case TOK_LESS_EQ:
        return "<=";

    case TOK_GREATER:
        return ">";

    case TOK_GREATER_EQ:
        return ">=";

    case TOK_EQ_EQ:
        return "==";

    case TOK_NOT_EQ:
        return "!=";
        
    case TOK_NOT:
        return "!";

    case TOK_AND:
        return "&&";

    case TOK_OR:
        return "||";

    default:
        return NULL;
    }
}

// Parses unary operators and terms
static ErrorCode parse_prefix(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *unary = NULL;
    ASTNode *operand = NULL;
    const char *operator_name;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    if (parser_check(parser, TOK_PLUS) || parser_check(parser, TOK_MINUS) || parser_check(parser, TOK_NOT)) {

        operator_name = get_operator_name(parser->current_token.type);

        unary = ast_create(AST_UNARY_OP, operator_name);
        if (unary == NULL)
            return ERR_INTERNAL;

        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        // Parse the operand recursively.
        err = parse_prefix(parser, &operand);
        if (err != ERR_NONE)
            goto cleanup;

        err = ast_add_child(unary, operand);
        if (err != ERR_NONE)
            goto cleanup;

        operand = NULL;

        *node = unary;
        return ERR_NONE;
    }

    return parse_term(parser, node);

cleanup:
    ast_free(unary);
    ast_free(operand);
    return err;
}

// Parses an expression using precedence climbing
static ErrorCode parse_expression_precedence(Parser *parser, ASTNode **node, int min_precedence) {
    ErrorCode err;
    ASTNode *left = NULL;
    ASTNode *right = NULL;
    ASTNode *binary = NULL;

    enum token_type operator_type;
    int precedence;
    const char *operator_name;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    // Parse the left operand
    err = parse_prefix(parser, &left);
    if (err != ERR_NONE)
        goto cleanup;

    // Process binary operators
    while (true) {
        operator_type = parser->current_token.type;
        precedence = get_operator_precedence(operator_type);

        // No operator or operator with insufficient precedence
        if (precedence < min_precedence || precedence == 0)
            break;

        operator_name = get_operator_name(operator_type);
        if (operator_name == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        // Consume the operator
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        // Parse the right operand
        // Adding 1 makes binary operators left-associative
        err = parse_expression_precedence(parser, &right, precedence + 1);

        if (err != ERR_NONE)
            goto cleanup;

        // Create binary operation node
        binary = ast_create(AST_BINARY_OP, operator_name);
        if (binary == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        err = ast_add_child(binary, left);
        if (err != ERR_NONE)
            goto cleanup;

        left = NULL;

        err = ast_add_child(binary, right);
        if (err != ERR_NONE)
            goto cleanup;

        right = NULL;

        left = binary;
        binary = NULL;

        // Relational and equality operators are non-associative
        // Reject another operator from the same precedence group
        if (is_non_associative_operator(operator_type) &&
            get_operator_precedence(parser->current_token.type) == precedence) {

            err = ERR_SYNTAX;
            goto cleanup;
        }
    }

    *node = left;
    return ERR_NONE;

cleanup:
    ast_free(left);
    ast_free(right);
    ast_free(binary);

    return err;
}

// Public expression parser
ErrorCode parse_expression(Parser *parser, ASTNode **node) {
    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    return parse_expression_precedence(parser, node, PREC_OR);
}

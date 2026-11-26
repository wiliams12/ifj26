// Marco Šuga - xsugama00

#include "parser.h"
#include "ast.h"
#include "error.h"
#include "expression_parser.h"
#include "parser.h"
#include <stdlib.h>
#include <string.h>

#include <stdio.h>

// Internal functions for parser (ot encapsulated functions)
static ErrorCode parse_function(Parser *parser, ASTNode **node, bool *is_main);
static const char *get_type_name(enum token_type type);
static ErrorCode parse_type(Parser *parser, ASTNode **node);

static ErrorCode parse_parameter(Parser *parser, ASTNode **node);
static ErrorCode parse_parameter_list(Parser *parser, ASTNode **node);
static ErrorCode parse_block(Parser *parser, ASTNode **node);
static ErrorCode parse_statement(Parser *parser, ASTNode **node);
static ErrorCode parse_import(Parser *parser);

// internal functions for statement parsing
static ErrorCode parse_variable_declaration(Parser *parser, ASTNode **node);
static ErrorCode parse_assignment(Parser *parser, ASTNode **node);
static ErrorCode parse_return(Parser *parser, ASTNode **node);
static ErrorCode parse_while(Parser *parser, ASTNode **node);
static ErrorCode parse_expression_statement(Parser *parser, ASTNode **node);

// extension CONTROL functions
static ErrorCode parse_for(Parser *parser, ASTNode **node);
static ErrorCode parse_for_body(Parser *parser, ASTNode **body);
static bool check_word(const Parser *parser, const char *word);

// inicialize parser token
void parser_init(Parser *parser, FILE *input) {
    if (parser == NULL || input == NULL)
        error_exit("Invalid parser initialisation", ERR_INTERNAL, 0);

    parser->input = input;

    parser->current_token.value = NULL;
    parser->lookahead_token.value = NULL;

    parser->has_current = false;
    parser->has_lookahead = false;

    // Load first token
    parser->current_token = next_token(parser->input);
    parser->has_current = true;

    // Load lookahead only if current token is not EOF
    if (parser->current_token.type != TOK_EOF) {
        parser->lookahead_token = next_token(parser->input);
        parser->has_lookahead = true;
    }
}

// checking if parser has some token after the current one and if so returning
// it
const struct Token *parser_peek(const Parser *parser) {
    if (parser == NULL || !parser->has_lookahead)
        return NULL;

    return &parser->lookahead_token;
}

// moving on to the next token
ErrorCode parser_advance(Parser *parser) {
    if (parser == NULL || !parser->has_current || !parser->has_lookahead)
        return ERR_INTERNAL;

    // Free the old current token
    free(parser->current_token.value);

    // Move lookahead to current
    parser->current_token = parser->lookahead_token;
    parser->has_current = true;

    // Clear lookahead
    parser->lookahead_token.value = NULL;
    parser->has_lookahead = false;

    // Do not load another token after EOF
    if (parser->current_token.type == TOK_EOF)
        return ERR_NONE;

    // Load next lookahead token
    parser->lookahead_token = next_token(parser->input);
    parser->has_lookahead = true;

    return ERR_NONE;
}

// freeing function
void parser_free(Parser *parser) {
    if (parser == NULL)
        return;

    if (parser->has_current)
        free(parser->current_token.value);

    if (parser->has_lookahead)
        free(parser->lookahead_token.value);

    // Deletion of parser context
    parser->current_token.value = NULL;
    parser->lookahead_token.value = NULL;

    parser->has_current = false;
    parser->has_lookahead = false;
    parser->input = NULL;
}

// comparing current token type with expected token type
bool parser_check(const Parser *parser, enum token_type type) {
    if (parser == NULL || !parser->has_current)
        return false;

    return parser->current_token.type == type;
}

// consuming the token if true and then advancing
bool parser_match(Parser *parser, enum token_type type) {
    if (!parser_check(parser, type))
        return false;

    return parser_advance(parser) == ERR_NONE;
}

// if match fails, create an error code
ErrorCode parser_expect(Parser *parser, enum token_type type) {
    if (!parser_check(parser, type))
        return ERR_SYNTAX;

    return parser_advance(parser);
}

// parsing the mandatory import statement
static ErrorCode parse_import(Parser *parser) {
    ErrorCode err;

    err = parser_expect(parser, TOK_KW_IMPORT);
    if (err != ERR_NONE)
        return err;

    if (!parser_check(parser, TOK_IDENTIFIER))
        return ERR_SYNTAX;

    if (parser->current_token.value == NULL ||
        strcmp(parser->current_token.value, "ifj26") != 0)
        return ERR_SYNTAX;

    err = parser_advance(parser);
    if (err != ERR_NONE)
        return err;

    err = parser_expect(parser, TOK_DOT);
    if (err != ERR_NONE)
        return err;

    err = parser_expect(parser, TOK_MUL);
    if (err != ERR_NONE)
        return err;

    err = parser_expect(parser, TOK_NEWLINE);
    if (err != ERR_NONE)
        return err;

    return ERR_NONE;
}

// Parsing the entire IFJ26 program
ErrorCode parse_program(Parser *parser, ASTNode **root) {
    ErrorCode err;
    ASTNode *program = NULL;

    bool has_main = false;

    if (parser == NULL || root == NULL)
        return ERR_INTERNAL;

    *root = NULL;

    while (parser_check(parser, TOK_NEWLINE)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            return err;
    }

    // parse mandatory import
    err = parse_import(parser);
    if (err != ERR_NONE)
        return err;

    // create root AST node
    program = ast_create(AST_PROGRAM, NULL);
    if (program == NULL)
        return ERR_INTERNAL;

    // skip empty lines
    while (parser_check(parser, TOK_NEWLINE)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;
    }

    while (!parser_check(parser, TOK_EOF)) {
        ASTNode *function_node = NULL;
        bool is_main = false;

        if (!parser_check(parser, TOK_KW_DEF) &&
            !parser_check(parser, TOK_ANNOTATION)) {
            err = ERR_SYNTAX;
            goto cleanup;
        }

        // parse one function
        err = parse_function(parser, &function_node, &is_main);
        if (err != ERR_NONE) {
            ast_free(function_node);
            goto cleanup;
        }

        // check for duplicate main function
        if (is_main) {
            if (has_main) {
                ast_free(function_node);
                err = ERR_REDEFINED;
                goto cleanup;
            }

            has_main = true;
        }

        // add to AST
        err = ast_add_child(program, function_node);
        if (err != ERR_NONE) {
            ast_free(function_node);
            goto cleanup;
        }

        // ownership transferred to program
        function_node = NULL;

        // skip empty lines between functions
        while (parser_check(parser, TOK_NEWLINE)) {
            err = parser_advance(parser);
            if (err != ERR_NONE)
                goto cleanup;
        }
    }

    // every program must contain exactly one @main function
    if (!has_main) {
        err = ERR_UNDEFINED;
        goto cleanup;
    }

    // parsing successful
    *root = program;
    return ERR_NONE;

cleanup:
    ast_free(program);
    return err;
}

// Parsing one function definition
static ErrorCode parse_function(Parser *parser, ASTNode **node, bool *is_main) {
    ErrorCode err;
    ASTNode *function = NULL;
    ASTNode *parameter_list = NULL;
    ASTNode *return_type = NULL;
    ASTNode *block = NULL;
    ASTNode *body = NULL;

    if (parser == NULL || node == NULL || is_main == NULL)
        return ERR_INTERNAL;

    *node = NULL;
    *is_main = false;

    // check for @main annotation
    if (parser_check(parser, TOK_ANNOTATION)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            return err;

        if (!parser_check(parser, TOK_IDENTIFIER))
            return ERR_SYNTAX;

        if (parser->current_token.value == NULL)
            return ERR_INTERNAL;

        // only the @main annotation is supported.
        if (strcmp(parser->current_token.value, "main") != 0)
            return ERR_SYNTAX;

        *is_main = true;

        err = parser_advance(parser);
        if (err != ERR_NONE)
            return err;

        // allow newline between annotation and function definition
        if (parser_check(parser, TOK_NEWLINE)) {
            err = parser_advance(parser);
            if (err != ERR_NONE)
                return err;
        }
    }

    // expect 'def'
    err = parser_expect(parser, TOK_KW_DEF);
    if (err != ERR_NONE)
        return err;

    // check function name
    if (!parser_check(parser, TOK_IDENTIFIER))
        return ERR_SYNTAX;

    if (parser->current_token.value == NULL)
        return ERR_INTERNAL;

    function = ast_create(AST_FUNCTION, parser->current_token.value);
    if (function == NULL)
        return ERR_INTERNAL;

    function->is_main = *is_main;

    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    // PARAMLISTS: zero, one or several parameter lists; every list is a
    // separate AST_PARAMETER_LIST child of the function (no list = no child)
    while (parser_check(parser, TOK_L_PARENTHESIS)) {
        err = parse_parameter_list(parser, &parameter_list);
        if (err != ERR_NONE)
            goto cleanup;

        err = ast_add_child(function, parameter_list);
        if (err != ERR_NONE)
            goto cleanup;

        parameter_list = NULL;
    }

    if (parser_check(parser, TOK_COLON)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        err = parse_type(parser, &return_type);
        if (err != ERR_NONE)
            goto cleanup;
    } else {
        return_type = ast_create(AST_TYPE, NULL);
        if (return_type == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }
    }

    err = ast_add_child(function, return_type);
    if (err != ERR_NONE)
        goto cleanup;

    return_type = NULL;

    // expect '=' before function body
    err = parser_expect(parser, TOK_ASSIGN);
    if (err != ERR_NONE)
        goto cleanup;

    // parse function body
    if (parser_check(parser, TOK_NEWLINE)) {
        // multiline function body
        err = parse_block(parser, &block);
        if (err != ERR_NONE)
            goto cleanup;
    } else {
        // single expression function body
        block = ast_create(AST_BLOCK, NULL);
        if (block == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        // parse function body as an expression statement
        err = parse_expression_statement(parser, &body);

        if (err != ERR_NONE)
            goto cleanup;

        err = ast_add_child(block, body);
        if (err != ERR_NONE)
            goto cleanup;

        body = NULL;
    }

    err = ast_add_child(function, block);
    if (err != ERR_NONE)
        goto cleanup;

    block = NULL;

    *node = function;
    return ERR_NONE;

cleanup:
    ast_free(function);
    ast_free(parameter_list);
    ast_free(return_type);
    ast_free(block);
    ast_free(body);

    return err;
}

// naming tokens so we dont have to access value in further functions(that would
// cause trouble since value of Int == NULL...)
static const char *get_type_name(enum token_type type) {
    switch (type) {
    case TOK_KW_INT:
        return "Int";
    case TOK_KW_DOUBLE:
        return "Double";
    case TOK_KW_STRING:
        return "String";
    case TOK_KW_UNIT:
        return "Unit";
    case TOK_KW_BOOLEAN:
        return "Boolean";
    default:
        return NULL;
    }
}

// creating ast node and moving parser to the next token
static ErrorCode parse_type(Parser *parser, ASTNode **node) {
    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    const char *type_name = get_type_name(parser->current_token.type);
    // AI generated fix for tests - prompt: Fix my parser so it passes the tests
    //  the scanner returns the keyword Boolean without a value, while the
    //  literals true/false (TOK_KW_BOOLEAN with a value) are not a type
    if (parser->current_token.type == TOK_KW_BOOLEAN &&
        parser->current_token.value != NULL &&
        strcmp(parser->current_token.value, "Boolean") != 0)
        return ERR_SYNTAX;

    if (type_name == NULL)
        return ERR_SYNTAX;

    *node = ast_create(AST_TYPE, type_name);
    if (*node == NULL)
        return ERR_INTERNAL;

    return parser_advance(parser);
}

static ErrorCode parse_parameter(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *parameter = NULL;
    ASTNode *type = NULL;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    // check parameter name
    if (!parser_check(parser, TOK_IDENTIFIER))
        return ERR_SYNTAX;

    if (parser->current_token.value == NULL)
        return ERR_INTERNAL;

    // create parameter node
    parameter = ast_create(AST_PARAMETER, parser->current_token.value);
    if (parameter == NULL)
        return ERR_INTERNAL;

    // consume parameter name
    err = parser_advance(parser);
    if (err != ERR_NONE) {
        ast_free(parameter);
        return err;
    }

    // expect colon
    err = parser_expect(parser, TOK_COLON);
    if (err != ERR_NONE) {
        ast_free(parameter);
        return err;
    }

    // parse parameter type
    err = parse_type(parser, &type);
    if (err != ERR_NONE) {
        ast_free(parameter);
        ast_free(type);
        return err;
    }

    // add type as parameter child
    err = ast_add_child(parameter, type);
    if (err != ERR_NONE) {
        ast_free(parameter);
        ast_free(type);
        return err;
    }

    *node = parameter;

    return ERR_NONE;
}

// parses parameters and checks for parantheses or ":"
static ErrorCode parse_parameter_list(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *parameter_list = NULL;
    ASTNode *parameter = NULL;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    // create parameter list node
    parameter_list = ast_create(AST_PARAMETER_LIST, NULL);
    if (parameter_list == NULL)
        return ERR_INTERNAL;

    if (!parser_check(parser, TOK_L_PARENTHESIS)) {
        *node = parameter_list;
        return ERR_NONE;
    }

    // consume opening parenthesis
    err = parser_advance(parser);
    if (err != ERR_NONE) {
        ast_free(parameter_list);
        return err;
    }

    // check for empty parameter list: ()
    if (parser_check(parser, TOK_R_PARENTHESIS)) {
        err = parser_advance(parser);
        if (err != ERR_NONE) {
            ast_free(parameter_list);
            return err;
        }

        *node = parameter_list;
        return ERR_NONE;
    }

    // parse parameters
    while (true) {
        err = parse_parameter(parser, &parameter);
        if (err != ERR_NONE) {
            ast_free(parameter_list);
            ast_free(parameter);
            return err;
        }

        err = ast_add_child(parameter_list, parameter);
        if (err != ERR_NONE) {
            ast_free(parameter_list);
            ast_free(parameter);
            return err;
        }

        parameter = NULL;

        // check for comma
        if (!parser_check(parser, TOK_COMMA))
            break;

        err = parser_advance(parser);
        if (err != ERR_NONE) {
            ast_free(parameter_list);
            return err;
        }
        if (parser_check(parser, TOK_R_PARENTHESIS))
            break;
    }

    // expect closing parenthesis
    err = parser_expect(parser, TOK_R_PARENTHESIS);
    if (err != ERR_NONE) {
        ast_free(parameter_list);
        return err;
    }

    *node = parameter_list;
    return ERR_NONE;
}

static ErrorCode parse_block(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *block = NULL;
    ASTNode *statement = NULL;
    bool compound_statement;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    block = ast_create(AST_BLOCK, NULL);
    if (block == NULL)
        return ERR_INTERNAL;

    err = parser_expect(parser, TOK_NEWLINE);
    if (err != ERR_NONE)
        goto cleanup;

    // AI generated code - Perplexity : Fix the issue that causes tests to fail
    // in parsing stage
    //  comment-only lines make the scanner emit extra NEWLINE tokens
    while (parser_check(parser, TOK_NEWLINE)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;
    }

    err = parser_expect(parser, TOK_INDENT);
    if (err != ERR_NONE)
        goto cleanup;

    // parse statements until the block ends
    while (!parser_check(parser, TOK_DEDENT)) {

        if (parser_check(parser, TOK_EOF)) {
            err = ERR_SYNTAX;
            goto cleanup;
        }

        if (parser_check(parser, TOK_NEWLINE)) {
            err = parser_advance(parser);
            if (err != ERR_NONE)
                goto cleanup;

            continue;
        }

        // parse a statement
        err = parse_statement(parser, &statement);
        if (err != ERR_NONE)
            goto cleanup;

        compound_statement = statement->type == AST_IF ||
                             statement->type == AST_WHILE ||
                             statement->type == AST_FOR;

        // move ownership of statement to a block
        err = ast_add_child(block, statement);
        if (err != ERR_NONE)
            goto cleanup;

        statement = NULL;

        // separation of statements check and dedent check
        if (parser_check(parser, TOK_DEDENT))
            break;

        if (parser_check(parser, TOK_NEWLINE) ||
            parser_check(parser, TOK_SEMICOLON)) {

            err = parser_advance(parser);
            if (err != ERR_NONE)
                goto cleanup;

        } else if (!compound_statement) {
            err = ERR_SYNTAX;
            goto cleanup;
        }
    }

    if (block->children_count == 0) {
        err = ERR_SYNTAX;
        goto cleanup;
    }

    // consuming dedent
    err = parser_expect(parser, TOK_DEDENT);
    if (err != ERR_NONE)
        goto cleanup;

    *node = block;
    return ERR_NONE;

cleanup:
    ast_free(block);
    ast_free(statement);
    return err;
}

static ErrorCode parse_statement(Parser *parser, ASTNode **node) {
    const struct Token *lookahead;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    switch (parser->current_token.type) {

    case TOK_KW_VAL:
    case TOK_KW_VAR:
        return parse_variable_declaration(parser, node);

    case TOK_KW_RETURN:
        return parse_return(parser, node);

    case TOK_KW_IF:
        return parse_if(parser, node);

    case TOK_KW_WHILE:
        return parse_while(parser, node);

    case TOK_KW_FOR:
        return parse_for(parser, node);

    case TOK_IDENTIFIER:
        lookahead = parser_peek(parser);

        if (lookahead == NULL)
            return ERR_INTERNAL;

        if (lookahead->type == TOK_ASSIGN)
            return parse_assignment(parser, node);

        return parse_expression_statement(parser, node);

    case TOK_LITERAL:
    case TOK_KW_BOOLEAN:
    case TOK_L_PARENTHESIS:
    case TOK_PLUS:
    case TOK_MINUS:
    case TOK_NOT:
        return parse_expression_statement(parser, node);

    default:
        return ERR_SYNTAX;
    }
}

static ErrorCode parse_variable_declaration(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *declaration = NULL;
    ASTNode *type = NULL;
    ASTNode *initializer = NULL;
    const char *variable_name;
    bool is_mutable;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    // determining mutability
    if (parser_check(parser, TOK_KW_VAR)) {
        is_mutable = true;
    } else if (parser_check(parser, TOK_KW_VAL)) {
        is_mutable = false;
    } else {
        return ERR_SYNTAX;
    }

    // consume val or var
    err = parser_advance(parser);
    if (err != ERR_NONE)
        return err;

    if (!parser_check(parser, TOK_IDENTIFIER))
        return ERR_SYNTAX;

    if (parser->current_token.value == NULL)
        return ERR_INTERNAL;

    variable_name = parser->current_token.value;

    declaration = ast_create(AST_VAR_DECL, variable_name);
    if (declaration == NULL)
        return ERR_INTERNAL;

    declaration->is_mutable = is_mutable;

    // consume ID
    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    if (parser_check(parser, TOK_COLON)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        err = parse_type(parser, &type);
        if (err != ERR_NONE)
            goto cleanup;
    } else {
        type = ast_create(AST_TYPE, NULL);
        if (type == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }
    }

    // add type as first child
    err = ast_add_child(declaration, type);
    if (err != ERR_NONE)
        goto cleanup;

    type = NULL;

    err = parser_expect(parser, TOK_ASSIGN);
    if (err != ERR_NONE)
        goto cleanup;

    // parse initializer as a complete expression
    err = parse_expression(parser, &initializer);

    if (err != ERR_NONE)
        goto cleanup;

    err = ast_add_child(declaration, initializer);
    if (err != ERR_NONE)
        goto cleanup;

    initializer = NULL;

    *node = declaration;
    return ERR_NONE;

cleanup:
    ast_free(declaration);
    ast_free(type);
    ast_free(initializer);

    return err;
}

// creating a node in AST- assigned value do variable
static ErrorCode parse_assignment(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *assignment = NULL;
    ASTNode *right_side = NULL;
    const char *variable_name;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    if (!parser_check(parser, TOK_IDENTIFIER))
        return ERR_SYNTAX;

    if (parser->current_token.value == NULL)
        return ERR_INTERNAL;

    variable_name = parser->current_token.value;

    assignment = ast_create(AST_ASSIGNMENT, variable_name);
    if (assignment == NULL)
        return ERR_INTERNAL;

    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    err = parser_expect(parser, TOK_ASSIGN);
    if (err != ERR_NONE)
        goto cleanup;

    // parse right side as a complete expression
    err = parse_expression(parser, &right_side);

    if (err != ERR_NONE)
        goto cleanup;

    err = ast_add_child(assignment, right_side);
    if (err != ERR_NONE)
        goto cleanup;

    right_side = NULL;

    *node = assignment;
    return ERR_NONE;

cleanup:
    ast_free(assignment);
    ast_free(right_side);

    return err;
}

ErrorCode parse_function_call(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *function_call = NULL;
    ASTNode *argument_list = NULL;
    ASTNode *argument = NULL;
    const char *function_name;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    if (!parser_check(parser, TOK_IDENTIFIER))
        return ERR_SYNTAX;

    if (parser->current_token.value == NULL)
        return ERR_INTERNAL;

    function_name = parser->current_token.value;

    // creating a new node for function call
    function_call = ast_create(AST_FUNCTION_CALL, function_name);
    if (function_call == NULL)
        return ERR_INTERNAL;

    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    // PARAMLISTS: f(1)(2, 3) - one AST_ARGUMENT_LIST child per argument list
    do {
        err = parser_expect(parser, TOK_L_PARENTHESIS);
        if (err != ERR_NONE)
            goto cleanup;

        argument_list = ast_create(AST_ARGUMENT_LIST, NULL);
        if (argument_list == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        if (!parser_check(parser, TOK_R_PARENTHESIS)) {
            while (true) {

                // Parse a complete expression as an argument
                err = parse_expression(parser, &argument);
                if (err != ERR_NONE)
                    goto cleanup;

                if (argument == NULL) {
                    err = ERR_INTERNAL;
                    goto cleanup;
                }

                err = ast_add_child(argument_list, argument);
                if (err != ERR_NONE)
                    goto cleanup;

                // Ownership was transferred to argument_list
                argument = NULL;

                // Check whether another argument follows
                if (parser_check(parser, TOK_COMMA)) {
                    err = parser_advance(parser);
                    if (err != ERR_NONE)
                        goto cleanup;

                    if (parser_check(parser, TOK_R_PARENTHESIS))
                        break;

                    continue;
                }

                break;
            }
        }

        err = parser_expect(parser, TOK_R_PARENTHESIS);
        if (err != ERR_NONE)
            goto cleanup;

        err = ast_add_child(function_call, argument_list);
        if (err != ERR_NONE)
            goto cleanup;

        argument_list = NULL;
    } while (parser_check(parser, TOK_L_PARENTHESIS));

    *node = function_call;
    return ERR_NONE;

cleanup:
    ast_free(function_call);
    ast_free(argument_list);
    ast_free(argument);

    return err;
}

static ErrorCode parse_return(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *return_node = NULL;
    ASTNode *return_value = NULL;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    if (!parser_check(parser, TOK_KW_RETURN))
        return ERR_SYNTAX;

    return_node = ast_create(AST_RETURN, NULL);
    if (return_node == NULL)
        return ERR_INTERNAL;

    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    // checking for symbol after return
    if (parser_check(parser, TOK_NEWLINE) ||
        parser_check(parser, TOK_SEMICOLON) ||
        parser_check(parser, TOK_DEDENT) || parser_check(parser, TOK_EOF) ||
        parser_check(parser, TOK_KW_ELSE)) {

        *node = return_node;
        return ERR_NONE;
    }

    // Parse return value as a complete expression
    err = parse_expression(parser, &return_value);

    if (err != ERR_NONE)
        goto cleanup;

    err = ast_add_child(return_node, return_value);
    if (err != ERR_NONE)
        goto cleanup;

    return_value = NULL;

    *node = return_node;
    return ERR_NONE;

cleanup:
    ast_free(return_node);
    ast_free(return_value);

    return err;
}

// Parses one branch of an if expression
// A branch can be either a multiline block or a single expression
static ErrorCode parse_if_branch(Parser *parser, ASTNode **node) {
    ErrorCode err;
    ASTNode *block = NULL;
    ASTNode *statement = NULL;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    // Multiline branch: newline followed by an indented block
    if (parser_check(parser, TOK_NEWLINE)) {
        return parse_block(parser, node);
    }

    // Single-line branch: parse an expression statement
    if (parser_check(parser, TOK_KW_RETURN))
        err = parse_return(parser, &statement);
    else if (parser_check(parser, TOK_KW_IF))
        err = parse_if(parser,
                       &statement); // 'else if': AST_IF directly in the block -
                                    // This else if statement is AI generated as
                                    // well - Fix the issue with failing tests
    else
        err = parse_expression_statement(parser, &statement);

    if (err != ERR_NONE)
        goto cleanup;

    block = ast_create(AST_BLOCK, NULL);
    if (block == NULL) {
        err = ERR_INTERNAL;
        goto cleanup;
    }

    err = ast_add_child(block, statement);
    if (err != ERR_NONE)
        goto cleanup;

    statement = NULL;

    *node = block;
    return ERR_NONE;

cleanup:
    ast_free(block);
    ast_free(statement);

    return err;
}

ErrorCode parse_if(Parser *parser, ASTNode **node) {
    ErrorCode err;

    ASTNode *if_node = NULL;
    ASTNode *condition = NULL;
    ASTNode *then_block = NULL;
    ASTNode *else_block = NULL;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    if (!parser_check(parser, TOK_KW_IF))
        return ERR_SYNTAX;

    if_node = ast_create(AST_IF, NULL);
    if (if_node == NULL)
        return ERR_INTERNAL;

    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    // parse expression ends before then because thats not part of the
    // expression
    err = parse_expression(parser, &condition);
    if (err != ERR_NONE)
        goto cleanup;

    err = ast_add_child(if_node, condition);
    if (err != ERR_NONE)
        goto cleanup;

    condition = NULL;

    err = parser_expect(parser, TOK_KW_THEN);
    if (err != ERR_NONE)
        goto cleanup;

    err = parse_if_branch(parser, &then_block);
    if (err != ERR_NONE)
        goto cleanup;

    err = ast_add_child(if_node, then_block);
    if (err != ERR_NONE)
        goto cleanup;

    then_block = NULL;

    // 'else' may be on a new line: NEWLINE else
    if (parser_check(parser, TOK_NEWLINE)) {
        const struct Token *la = parser_peek(parser);
        if (la != NULL && la->type == TOK_KW_ELSE) {
            err = parser_advance(parser);
            if (err != ERR_NONE)
                goto cleanup;
        }
    }

    // else is optional (BOOLTHEN short if)
    if (parser_check(parser, TOK_KW_ELSE)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        err = parse_if_branch(parser, &else_block);
        if (err != ERR_NONE)
            goto cleanup;

        err = ast_add_child(if_node, else_block);
        if (err != ERR_NONE)
            goto cleanup;

        else_block = NULL;
    } else {
        else_block = ast_create(AST_BLOCK, NULL);
        if (else_block == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        err = ast_add_child(if_node, else_block);
        if (err != ERR_NONE)
            goto cleanup;

        else_block = NULL;
    }

    *node = if_node;
    return ERR_NONE;

cleanup:
    ast_free(if_node);
    ast_free(condition);
    ast_free(then_block);
    ast_free(else_block);

    return err;
}

// 'to', 'until', 'by' are not reserved words, so they arrive as identifiers
static bool check_word(const Parser *parser, const char *word) {
    return parser_check(parser, TOK_IDENTIFIER) &&
           parser->current_token.value != NULL &&
           strcmp(parser->current_token.value, word) == 0;
}

static ErrorCode parse_for(Parser *parser, ASTNode **node) {
    ErrorCode err;

    ASTNode *for_node = NULL;
    ASTNode *variable = NULL;
    ASTNode *start = NULL;
    ASTNode *end = NULL;
    ASTNode *step = NULL;
    ASTNode *guards = NULL;
    ASTNode *guard = NULL;
    ASTNode *body = NULL;

    const char *range_type = NULL;
    bool multiline = false;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    if (!parser_check(parser, TOK_KW_FOR))
        return ERR_SYNTAX;

    // Consume the 'for' keyword
    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    // Detect multiline header
    if (parser_check(parser, TOK_NEWLINE)) {
        multiline = true;

        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        err = parser_expect(parser, TOK_INDENT);
        if (err != ERR_NONE)
            goto cleanup;
    }

    // Parse the loop variable
    if (!parser_check(parser, TOK_IDENTIFIER) ||
        parser->current_token.value == NULL) {
        err = ERR_SYNTAX;
        goto cleanup;
    }

    variable = ast_create(AST_IDENTIFIER, parser->current_token.value);
    if (variable == NULL) {
        err = ERR_INTERNAL;
        goto cleanup;
    }

    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    // Expect the generator operator '<-'
    err = parser_expect(parser, TOK_LEFT_ARROW);
    if (err != ERR_NONE)
        goto cleanup;

    // parse the beginning of the range
    err = parse_expression(parser, &start);
    if (err != ERR_NONE)
        goto cleanup;

    // determine whether the range is inclusive or exclusive
    if (check_word(parser, "to")) {
        range_type = "to";
    } else if (check_word(parser, "until")) {
        range_type = "until";
    } else {
        err = ERR_SYNTAX;
        goto cleanup;
    }

    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    err = parse_expression(parser, &end);
    if (err != ERR_NONE)
        goto cleanup;

    // parse an optional step
    if (check_word(parser, "by")) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        err = parse_expression(parser, &step);
        if (err != ERR_NONE)
            goto cleanup;
    } else {
        // Default step is 1
        step = ast_create(AST_LITERAL, "1");
        if (step == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }
    }

    guards = ast_create(AST_ARGUMENT_LIST, NULL);
    if (guards == NULL) {
        err = ERR_INTERNAL;
        goto cleanup;
    }

    // Parse guard conditions
    while (true) {
        if (multiline) {
            while (parser_check(parser, TOK_NEWLINE)) {
                err = parser_advance(parser);
                if (err != ERR_NONE)
                    goto cleanup;
            }
        }

        if (!parser_check(parser, TOK_KW_IF))
            break;

        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        err = parse_expression(parser, &guard);
        if (err != ERR_NONE)
            goto cleanup;

        err = ast_add_child(guards, guard);
        if (err != ERR_NONE)
            goto cleanup;

        guard = NULL;
    }

    // in a multiline header, leave its indentation level
    if (multiline) {
        err = parser_expect(parser, TOK_DEDENT);
        if (err != ERR_NONE)
            goto cleanup;
    }

    err = parser_expect(parser, TOK_KW_DO);
    if (err != ERR_NONE)
        goto cleanup;

    err = parse_for_body(parser, &body);
    if (err != ERR_NONE)
        goto cleanup;

    // create the AST node, its value stores "to" or "until"
    for_node = ast_create(AST_FOR, range_type);
    if (for_node == NULL) {
        err = ERR_INTERNAL;
        goto cleanup;
    }

    err = ast_add_child(for_node, variable);
    if (err != ERR_NONE)
        goto cleanup;
    variable = NULL;

    err = ast_add_child(for_node, start);
    if (err != ERR_NONE)
        goto cleanup;
    start = NULL;

    err = ast_add_child(for_node, end);
    if (err != ERR_NONE)
        goto cleanup;
    end = NULL;

    err = ast_add_child(for_node, step);
    if (err != ERR_NONE)
        goto cleanup;
    step = NULL;

    err = ast_add_child(for_node, guards);
    if (err != ERR_NONE)
        goto cleanup;
    guards = NULL;

    err = ast_add_child(for_node, body);
    if (err != ERR_NONE)
        goto cleanup;
    body = NULL;

    *node = for_node;
    return ERR_NONE;

cleanup:
    ast_free(for_node);
    ast_free(variable);
    ast_free(start);
    ast_free(end);
    ast_free(step);
    ast_free(guards);
    ast_free(guard);
    ast_free(body);

    return err;
}

static ErrorCode parse_while(Parser *parser, ASTNode **node) {
    ErrorCode err;

    ASTNode *while_node = NULL;
    ASTNode *condition = NULL;
    ASTNode *body = NULL;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    if (!parser_check(parser, TOK_KW_WHILE))
        return ERR_SYNTAX;

    while_node = ast_create(AST_WHILE, NULL);
    if (while_node == NULL)
        return ERR_INTERNAL;

    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    //* process condition*
    err = parse_expression(parser, &condition);

    if (err != ERR_NONE)
        goto cleanup;

    err = ast_add_child(while_node, condition);
    if (err != ERR_NONE)
        goto cleanup;

    condition = NULL;

    err = parser_expect(parser, TOK_KW_DO);
    if (err != ERR_NONE)
        goto cleanup;

    err = parse_block(parser, &body);
    if (err != ERR_NONE)
        goto cleanup;

    err = ast_add_child(while_node, body);
    if (err != ERR_NONE)
        goto cleanup;

    body = NULL;

    *node = while_node;
    return ERR_NONE;

cleanup:
    ast_free(while_node);
    ast_free(condition);
    ast_free(body);

    return err;
}

static ErrorCode parse_expression_statement(Parser *parser, ASTNode **node) {
    ErrorCode err;

    ASTNode *expression_statement = NULL;
    ASTNode *expression = NULL;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    // Parse the complete expression
    err = parse_expression(parser, &expression);
    if (err != ERR_NONE)
        goto cleanup;

    if (expression == NULL) {
        err = ERR_INTERNAL;
        goto cleanup;
    }

    // preserve the original AST structure for standalone function calls
    if (expression->type == AST_FUNCTION_CALL) {
        *node = expression;
        return ERR_NONE;
    }

    // wrap other expressions in AST_EXPRESSION_STATEMENT
    expression_statement = ast_create(AST_EXPRESSION_STATEMENT, NULL);
    if (expression_statement == NULL) {
        err = ERR_INTERNAL;
        goto cleanup;
    }

    err = ast_add_child(expression_statement, expression);
    if (err != ERR_NONE)
        goto cleanup;

    expression = NULL;

    *node = expression_statement;
    return ERR_NONE;

cleanup:
    ast_free(expression_statement);
    ast_free(expression);

    return err;
}

// Parses the body of a for loop.
// The body can be either a single statement or a multiline block.
static ErrorCode parse_for_body(Parser *parser, ASTNode **body) {
    ErrorCode err;
    ASTNode *block = NULL;
    ASTNode *statement = NULL;

    if (parser == NULL || body == NULL)
        return ERR_INTERNAL;

    *body = NULL;

    // Multiline body is already represented as AST_BLOCK
    if (parser_check(parser, TOK_NEWLINE))
        return parse_block(parser, body);

    // Single-line body must also be wrapped in AST_BLOCK
    err = parse_statement(parser, &statement);
    if (err != ERR_NONE)
        goto cleanup;

    block = ast_create(AST_BLOCK, NULL);
    if (block == NULL) {
        err = ERR_INTERNAL;
        goto cleanup;
    }

    err = ast_add_child(block, statement);
    if (err != ERR_NONE)
        goto cleanup;

    statement = NULL;

    *body = block;
    return ERR_NONE;

cleanup:
    ast_free(block);
    ast_free(statement);
    return err;
}

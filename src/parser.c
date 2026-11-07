//Marco Šuga - xsugama00

#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "error.h"
#include "expression_parser.h"

//Internal helper functions for parser (ot encapsulated functions)
static ErrorCode parse_function(Parser *parser, ASTNode **node, bool *is_main);
static const char *get_type_name(enum token_type type);
static ErrorCode parse_type(Parser *parser, ASTNode **node);

static ErrorCode parse_parameter(Parser *parser, ASTNode **node);
static ErrorCode parse_parameter_list(Parser *parser, ASTNode **node);
static ErrorCode parse_block(Parser *parser, ASTNode **node);
static ErrorCode parse_statement(Parser *parser, ASTNode **node);


//internal helper functions for statement parsing
static ErrorCode parse_variable_declaration(Parser *parser, ASTNode **node);
static ErrorCode parse_assignment(Parser *parser, ASTNode **node);
static ErrorCode parse_function_call(Parser *parser, ASTNode **node);
static ErrorCode parse_return(Parser *parser, ASTNode **node);
static ErrorCode parse_if(Parser *parser, ASTNode **node);
static ErrorCode parse_while(Parser *parser, ASTNode **node);
static ErrorCode parse_expression_statement(Parser *parser, ASTNode **node);


//inicialize parser token
void parser_init(Parser *parser, FILE *input)
{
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

//checking if parser has some token after the current one and if so returning it
const struct Token *parser_peek(const Parser *parser)
{
    if (parser == NULL || !parser->has_lookahead)
        return NULL;

    return &parser->lookahead_token;
}

//moving on to the next token
ErrorCode parser_advance(Parser *parser)
{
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


//freeing function
void parser_free(Parser *parser)
{
    if (parser == NULL)
        return;

    if (parser->has_current)
        free(parser->current_token.value);

    if (parser->has_lookahead)
        free(parser->lookahead_token.value);

    //Deletion of parser context
    parser->current_token.value = NULL;
    parser->lookahead_token.value = NULL;

    parser->has_current = false;
    parser->has_lookahead = false;
    parser->input = NULL;
}

//comparing current token type with expected token type
bool parser_check(const Parser *parser, enum token_type type){
    if (parser == NULL || !parser->has_current)
        return false;

    return parser->current_token.type == type;
}

//consuming the token if true and then advancing
bool parser_match(Parser *parser, enum token_type type)
{
    if (!parser_check(parser, type))
        return false;

    return parser_advance(parser) == ERR_NONE;
}

//if match fails, create an error code
ErrorCode parser_expect(Parser *parser, enum token_type type)
{
    if (!parser_check(parser, type))
        return ERR_SYNTAX;

    return parser_advance(parser);
}

 //parsing the mandatory import statement
static ErrorCode parse_import(Parser *parser)
{
    ErrorCode err;

    err = parser_expect(parser, TOK_KW_IMPORT);
    if (err != ERR_NONE)
        return err;

    if (!parser_check(parser, TOK_IDENTIFIER))
        return ERR_SYNTAX;

    if (parser->current_token.value == NULL || strcmp(parser->current_token.value, "ifj26") != 0)
        return ERR_SYNTAX;

    err = parser_advance(parser);
    if (err != ERR_NONE)
        return err;

    err = parser_expect(parser, TOK_DOT);
    if (err != ERR_NONE)
        return err;

    err = parser_expect(parser, TOK_STAR);
    if (err != ERR_NONE)
        return err;

    err = parser_expect(parser, TOK_NEWLINE);
    if (err != ERR_NONE)
        return err;

    return ERR_NONE;
}

//Parsing the entire IFJ26 program 
ErrorCode parse_program(Parser *parser, ASTNode **root)
{
    ErrorCode err;
    int function_count = 0;
    bool has_main = false;

    if (parser == NULL || root == NULL)
        return ERR_INTERNAL;

    //initialize AST root
    *root = NULL;

    //parse mandatory import 
    err = parse_import(parser);
    if (err != ERR_NONE)
        return err;

    //skip empty lines
    while (parser_check(parser, TOK_NEWLINE)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            return err;
    }

    //parse function definitions 
    while (!parser_check(parser, TOK_EOF)) {
        ASTNode *function_node = NULL;
        bool is_main = false;

        //check whether a function definition starts here 
        if (!parser_check(parser, TOK_KW_DEF) &&
            !parser_check(parser, TOK_ANNOTATION)) {
            return ERR_SYNTAX;
        }

        //parse one function 
        err = parse_function(parser, &function_node, &is_main);
        if (err != ERR_NONE) {
            ast_free(function_node);
            return err;
        }

        //check for duplicate main function 
        if (is_main) {
            if (has_main) {
                ast_free(function_node);
                return ERR_REDEFINED;
            }

            has_main = true;
        }

        function_count++;

        // TODO: Add function_node to the program AST 

        //skip empty lines between functions 
        while (parser_check(parser, TOK_NEWLINE)) {
            err = parser_advance(parser);
            if (err != ERR_NONE)
                return err;
        }
    }

    if (function_count == 0)
        return ERR_SYNTAX;

    if (!has_main)
        return ERR_UNDEFINED;

    return ERR_NONE;
}


// Parsing one function definition 
static ErrorCode parse_function(Parser *parser, ASTNode **node, bool *is_main)
{
    ErrorCode err;
    ASTNode *function = NULL;
    ASTNode *parameter_list = NULL;
    ASTNode *return_type = NULL;
    ASTNode *block = NULL;

    if (parser == NULL || node == NULL || is_main == NULL)
        return ERR_INTERNAL;

    *node = NULL;
    *is_main = false;

    // Check for @main annotation
    if (parser_check(parser, TOK_ANNOTATION)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            return err;

        if (!parser_check(parser, TOK_IDENTIFIER))
            return ERR_SYNTAX;

        if (parser->current_token.value == NULL)
            return ERR_INTERNAL;

        *is_main = true;

        err = parser_advance(parser);
        if (err != ERR_NONE)
            return err;

        // Allow newline between annotation and function definition
        if (parser_check(parser, TOK_NEWLINE)) {
            err = parser_advance(parser);
            if (err != ERR_NONE)
                return err;
        }
    }

    // Expect 'def'
    err = parser_expect(parser, TOK_KW_DEF);
    if (err != ERR_NONE)
        return err;

    // Check function name
    if (!parser_check(parser, TOK_IDENTIFIER))
        return ERR_SYNTAX;

    if (parser->current_token.value == NULL)
        return ERR_INTERNAL;

    // Create function node before advancing
    function = ast_create(AST_FUNCTION, parser->current_token.value);
    if (function == NULL)
        return ERR_INTERNAL;

    // Consume function name
    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;

    // Parse parameter list (parentheses are optional)
    err = parse_parameter_list(parser, &parameter_list);
    if (err != ERR_NONE)
        goto cleanup;

    err = ast_add_child(function, parameter_list);
    if (err != ERR_NONE)
        goto cleanup;

    parameter_list = NULL;

    // Parse optional return type
    if (parser_check(parser, TOK_COLON)) {
        err = parser_advance(parser);
        if (err != ERR_NONE)
            goto cleanup;

        err = parse_type(parser, &return_type);
        if (err != ERR_NONE)
            goto cleanup;
    } else {
        // NULL value means that the return type is inferred.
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

    // Expect '=' before function body
    err = parser_expect(parser, TOK_ASSIGN);
    if (err != ERR_NONE)
        goto cleanup;

    // Parse function body
    err = parse_block(parser, &block);
    if (err != ERR_NONE)
        goto cleanup;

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
    return err;
}

//naming tokens so we dont have to access value in further functions(that would cause trouble since value of Int == NULL...)
static const char *get_type_name(enum token_type type)
{
    switch (type) {
        case TOK_KW_INT:     return "Int";
        case TOK_KW_DOUBLE:  return "Double";
        case TOK_KW_STRING:  return "String";
        case TOK_KW_UNIT:    return "Unit";
        case TOK_KW_BOOLEAN: return "Boolean";
        default:             return NULL;
    }
}

//creating ast node and moving parser to the next token
static ErrorCode parse_type(Parser *parser, ASTNode **node)
{
    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    const char *type_name = get_type_name(parser->current_token.type);

    if (type_name == NULL)
        return ERR_SYNTAX;

    *node = ast_create(AST_TYPE, type_name);
    if (*node == NULL)
        return ERR_INTERNAL;

    return parser_advance(parser);
}


static ErrorCode parse_parameter(Parser *parser, ASTNode **node)
{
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

    //create parameter node
    parameter = ast_create(AST_PARAMETER, parser->current_token.value);
    if (parameter == NULL)
        return ERR_INTERNAL;

    //consume parameter name
    err = parser_advance(parser);
    if (err != ERR_NONE) {
        ast_free(parameter);
        return err;
    }

    //expect colon
    err = parser_expect(parser, TOK_COLON);
    if (err != ERR_NONE) {
        ast_free(parameter);
        return err;
    }

    //parse parameter type
    err = parse_type(parser, &type);
    if (err != ERR_NONE) {
        ast_free(parameter);
        ast_free(type);
        return err;
    }

    //add type as parameter child
    err = ast_add_child(parameter, type);
    if (err != ERR_NONE) {
        ast_free(parameter);
        ast_free(type);
        return err;
    }

    *node = parameter;

    return ERR_NONE;
}


//parses parameters and checks for parantheses or ":"
static ErrorCode parse_parameter_list(Parser *parser, ASTNode **node)
{
    ErrorCode err;
    ASTNode *parameter_list = NULL;
    ASTNode *parameter = NULL;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    //create parameter list node
    parameter_list = ast_create(AST_PARAMETER_LIST, NULL);
    if (parameter_list == NULL)
        return ERR_INTERNAL;

    if (!parser_check(parser, TOK_L_PARENTHESIS)) {
        *node = parameter_list;
        return ERR_NONE;
    }

    //consume opening parenthesis
    err = parser_advance(parser);
    if (err != ERR_NONE) {
        ast_free(parameter_list);
        return err;
    }

    //check for empty parameter list: ()
    if (parser_check(parser, TOK_R_PARENTHESIS)) {
        err = parser_advance(parser);
        if (err != ERR_NONE) {
            ast_free(parameter_list);
            return err;
        }

        *node = parameter_list;
        return ERR_NONE;
    }

    //parse parameters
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

        //check for comma
        if (!parser_check(parser, TOK_COMMA))
            break;

        err = parser_advance(parser);
        if (err != ERR_NONE) {
            ast_free(parameter_list);
            return err;
        }
    }

    //expect closing parenthesis
    err = parser_expect(parser, TOK_R_PARENTHESIS);
    if (err != ERR_NONE) {
        ast_free(parameter_list);
        return err;
    }

    *node = parameter_list;
    return ERR_NONE;
}


static ErrorCode parse_block(Parser *parser, ASTNode **node)
{
    ErrorCode err;
    ASTNode *block = NULL;
    ASTNode *statement = NULL;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    block = ast_create(AST_BLOCK, NULL);
    if (block == NULL)
        return ERR_INTERNAL;


    err = parser_expect(parser, TOK_NEWLINE);
    if (err != ERR_NONE)
        goto cleanup;

    err = parser_expect(parser, TOK_INDENT);
    if (err != ERR_NONE)
        goto cleanup;

    //parse statements until the block ends.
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

        //parse a statement
        err = parse_statement(parser, &statement);
        if (err != ERR_NONE)
            goto cleanup;

        //move ownership of statement to a block
        err = ast_add_child(block, statement);
        if (err != ERR_NONE)
            goto cleanup;

        statement = NULL;

        //separation of statements check and dedent check
        if (parser_check(parser, TOK_DEDENT))
            break;

        if (parser_check(parser, TOK_NEWLINE) ||
            parser_check(parser, TOK_TERMINATOR)) {

            err = parser_advance(parser);
            if (err != ERR_NONE)
                goto cleanup;

        } else {
            err = ERR_SYNTAX;
            goto cleanup;
        }
    }


    if (block->children_count == 0) {
        err = ERR_SYNTAX;
        goto cleanup;
    }

    //consuming dedent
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



static ErrorCode parse_statement(Parser *parser, ASTNode **node)
{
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

        case TOK_IDENTIFIER:
            lookahead = parser_peek(parser);

            if (lookahead == NULL)
                return ERR_INTERNAL;

            if (lookahead->type == TOK_L_PARENTHESIS)
                return parse_function_call(parser, node);

            if (lookahead->type == TOK_ASSIGN)
                return parse_assignment(parser, node);

            return parse_expression_statement(parser, node);

        case TOK_LITERAL:
        case TOK_L_PARENTHESIS:
        case TOK_PLUS:
        case TOK_MINUS:
            return parse_expression_statement(parser, node);

        default:
            return ERR_SYNTAX;
    }
}


static ErrorCode parse_variable_declaration(Parser *parser, ASTNode **node)
{
    ErrorCode err;
    ASTNode *declaration = NULL;
    ASTNode *type = NULL;
    ASTNode *initializer = NULL;
    const char *variable_name;
    bool is_mutable;

    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    //determining mutability
    if (parser_check(parser, TOK_KW_VAR)) {
        is_mutable = true;
    } else if (parser_check(parser, TOK_KW_VAL)) {
        is_mutable = false;
    } else {
        return ERR_SYNTAX;
    }

    //consume val or var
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

    //consume ID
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

    //add type as first child
    err = ast_add_child(declaration, type);
    if (err != ERR_NONE)
        goto cleanup;

    type = NULL;

    err = parser_expect(parser, TOK_ASSIGN);
    if (err != ERR_NONE)
        goto cleanup;

    //initializer can be function call or an expression
    if (parser_check(parser, TOK_IDENTIFIER)) {
        const struct Token *lookahead = parser_peek(parser);

        if (lookahead == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        if (lookahead->type == TOK_L_PARENTHESIS) {
            err = parse_function_call(parser, &initializer);
        } else {
            err = parse_expression(parser, &initializer);
        }
    } else {
        err = parse_expression(parser, &initializer);
    }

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


//creating a node in AST- assigned value do variable
static ErrorCode parse_assignment(Parser *parser, ASTNode **node)
{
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

    //right side can be function call or an expression
    if (parser_check(parser, TOK_IDENTIFIER)) {
        const struct Token *lookahead = parser_peek(parser);

        if (lookahead == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        if (lookahead->type == TOK_L_PARENTHESIS) {
            err = parse_function_call(parser, &right_side);
        } else {
            err = parse_expression(parser, &right_side);
        }
    } else {
        err = parse_expression(parser, &right_side);
    }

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


static ErrorCode parse_function_call(Parser *parser, ASTNode **node)
{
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

    //creating node of new fciton
    function_call = ast_create(AST_FUNCTION_CALL, function_name);
    if (function_call == NULL)
        return ERR_INTERNAL;


    err = parser_advance(parser);
    if (err != ERR_NONE)
        goto cleanup;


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

            //arg can be literal or id
            if (parser_check(parser, TOK_LITERAL)) {
                if (parser->current_token.value == NULL) {
                    err = ERR_INTERNAL;
                    goto cleanup;
                }

                argument = ast_create(
                    AST_LITERAL,
                    parser->current_token.value
                );
            }
            else if (parser_check(parser, TOK_IDENTIFIER)) {
                if (parser->current_token.value == NULL) {
                    err = ERR_INTERNAL;
                    goto cleanup;
                }

                argument = ast_create(
                    AST_IDENTIFIER,
                    parser->current_token.value
                );
            }
            else {
                err = ERR_SYNTAX;
                goto cleanup;
            }

            if (argument == NULL) {
                err = ERR_INTERNAL;
                goto cleanup;
            }

            err = ast_add_child(argument_list, argument);
            if (err != ERR_NONE)
                goto cleanup;

            argument = NULL;


            err = parser_advance(parser);
            if (err != ERR_NONE)
                goto cleanup;

            //if comma, we must expect an argument
            if (parser_check(parser, TOK_COMMA)) {
                err = parser_advance(parser);
                if (err != ERR_NONE)
                    goto cleanup;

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

    *node = function_call;
    return ERR_NONE;

cleanup:
    ast_free(function_call);
    ast_free(argument_list);
    ast_free(argument);

    return err;
}



static ErrorCode parse_return(Parser *parser, ASTNode **node)
{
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

    //checking for symbol after return
    if (parser_check(parser, TOK_NEWLINE) || parser_check(parser, TOK_TERMINATOR) || parser_check(parser, TOK_DEDENT) ||
        parser_check(parser, TOK_EOF)) {

        *node = return_node;
        return ERR_NONE;
    }

    if (parser_check(parser, TOK_IDENTIFIER)) {
        const struct Token *lookahead = parser_peek(parser);

        if (lookahead == NULL) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        if (lookahead->type == TOK_L_PARENTHESIS) {
            err = parse_function_call(parser, &return_value);
        } else {
            err = parse_expression(parser, &return_value);
        }
    } else {
        err = parse_expression(parser, &return_value);
    }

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


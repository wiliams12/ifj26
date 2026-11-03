//Marco Šuga - xsugama00

#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "error.h"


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

    //Parse function definitions 
    while (!parser_check(parser, TOK_EOF)) {

        if (!parser_check(parser, TOK_KW_DEF) && !parser_check(parser, TOK_ANNOTATION)) {
            return ERR_SYNTAX;
        }

        //parse one function 
        // TODO: call parse_function()

        function_count++;

        //skip empty lines between functions 
        while (parser_check(parser, TOK_NEWLINE)) {
            err = parser_advance(parser);
            if (err != ERR_NONE)
                return err;
        }
    }
    if (function_count == 0)
        return ERR_SYNTAX;

    return ERR_NONE;
}


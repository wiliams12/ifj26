//Marco Šuga - xsugama00

#include <stdlib.h>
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

    // load first token
    parser->current_token = next_token(parser->input);
    parser->has_current = true;

    // load next token
    parser->lookahead_token = next_token(parser->input);
    parser->has_lookahead = true;
}

//checking if parser has some token after the current one and if so returning it
const struct Token *parser_peek(const Parser *parser)
{
    if (parser == NULL || !parser->has_lookahead)
        return NULL;

    return &parser->lookahead_token;
}

//moving on to the next token
void parser_advance(Parser *parser)
{
    if (parser == NULL || !parser->has_lookahead)
        error_exit("Invalid parser state", ERR_INTERNAL, 0);

    // Check for advancing behind the end of input
    if (parser->has_current && parser->current_token.type == TOK_EOF)
        error_exit("Attempt to advance past EOF", ERR_INTERNAL, 0);

    if (parser->has_current)
        free(parser->current_token.value);

    //moving lookahead token to current
    parser->current_token = parser->lookahead_token;
    parser->has_current = true;

    parser->lookahead_token.value = NULL;
    parser->has_lookahead = false;

    if (parser->current_token.type == TOK_EOF) {
    parser->has_lookahead = false;
    parser->lookahead_token.value = NULL;
    return;
    }

    // Loading new token
    parser->lookahead_token = next_token(parser->input);
    parser->has_lookahead = true;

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
bool parser_match(Parser *parser, enum token_type type){
    if(!parser_check(parser, type)) return false;

    parser_advance(parser);
    return true;
}

//if match fails, create an error code
void parser_expect(Parser *parser, enum token_type type)
{
    if (!parser_match(parser, type))
        error_exit("Unexpected token", ERR_SYNTAX, 0);
}


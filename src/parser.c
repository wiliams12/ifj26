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


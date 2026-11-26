// Marco Suga - xsugama00

// Expression parser based on bottom-up precedence syntax analysis.
// Operators, parentheses and operands are driven by the precedence table
// below (rows = nearest terminal on the stack, columns = input symbol).
// Operands (literals, identifiers, calls, if-expressions, member chains)
// are parsed by parse_term and pushed on the stack as OPERAND terminals.

#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "expression_parser.h"
#include "parser_stack.h"

// Private function declarations
static ErrorCode parse_term(Parser *parser, ASTNode **node);
static const char *get_operator_name(enum token_type type);

// Parses an operand: literal, identifier, function call, if-expression,
// followed by chained member accesses Parentheses are NOT handled here, the
// precedence table handles them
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
    } else if (parser_check(parser, TOK_LITERAL) ||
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
    } else if (parser_check(parser, TOK_IDENTIFIER)) {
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

            // the scanner returns true/false as identifiers: they are literals
            bool is_bool_literal =
                strcmp(parser->current_token.value, "true") == 0 ||
                strcmp(parser->current_token.value, "false") == 0;

            term = ast_create(is_bool_literal ? AST_LITERAL : AST_IDENTIFIER,
                              parser->current_token.value);
            if (term == NULL) {
                err = ERR_INTERNAL;
                goto cleanup;
            }

            err = parser_advance(parser);
            if (err != ERR_NONE)
                goto cleanup;
        }
    } else {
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

// Returns the textual representation of an operator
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

// Precedence table
// '<' shift with handle marker, '=' shift without marker, '>' reduce,
// 'X' syntax error, 'A' accept (valid only for stack "$ E").
typedef enum {
    SYM_MUL,
    SYM_ADD,
    SYM_REL,
    SYM_EQ,
    SYM_AND,
    SYM_OR,
    SYM_UNARY,
    SYM_LPAREN,
    SYM_RPAREN,
    SYM_OPERAND,
    SYM_END,
    SYM_COUNT
} PrecSymbol;

static const char prec_table[SYM_COUNT][SYM_COUNT] = {
    //              MUL  ADD  REL  EQ   AND  OR   UN   LP   RP   OPE  END
    /* MUL     */ {'>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'},
    /* ADD     */ {'<', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'},
    /* REL     */ {'<', '<', 'X', '>', '>', '>', '<', '<', '>', '<', '>'},
    /* EQ      */ {'<', '<', '<', 'X', '>', '>', '<', '<', '>', '<', '>'},
    /* AND     */ {'<', '<', '<', '<', '>', '>', '<', '<', '>', '<', '>'},
    /* OR      */ {'<', '<', '<', '<', '<', '>', '<', '<', '>', '<', '>'},
    /* UNARY   */ {'>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'},
    /* LPAREN  */ {'<', '<', '<', '<', '<', '<', '<', '<', '=', '<', 'X'},
    /* RPAREN  */ {'>', '>', '>', '>', '>', '>', 'X', 'X', '>', 'X', '>'},
    /* OPERAND */ {'>', '>', '>', '>', '>', '>', 'X', 'X', '>', 'X', '>'},
    /* END     */ {'<', '<', '<', '<', '<', '<', '<', '<', 'X', '<', 'A'},
};

// Binary operator -> table symbol; SYM_COUNT if the token is not one
static PrecSymbol operator_symbol(enum token_type type) {
    switch (type) {
    case TOK_MUL:
    case TOK_DIV:
        return SYM_MUL;
    case TOK_PLUS:
    case TOK_MINUS:
        return SYM_ADD;
    case TOK_LESS:
    case TOK_LESS_EQ:
    case TOK_GREATER:
    case TOK_GREATER_EQ:
        return SYM_REL;
    case TOK_EQ_EQ:
    case TOK_NOT_EQ:
        return SYM_EQ;
    case TOK_AND:
        return SYM_AND;
    case TOK_OR:
        return SYM_OR;
    default:
        return SYM_COUNT;
    }
}

static bool is_binary_symbol(PrecSymbol symbol) {
    return symbol <= SYM_OR;
}

// Table symbol of a terminal stored on the stack
static PrecSymbol item_symbol(const ParserStackItem *item) {
    PrecSymbol symbol;

    if (item->is_unary)
        return SYM_UNARY;

    if (item->token == TOK_EOF)
        return SYM_END;

    if (item->token == TOK_L_PARENTHESIS)
        return SYM_LPAREN;

    if (item->token == TOK_R_PARENTHESIS)
        return SYM_RPAREN;

    symbol = operator_symbol(item->token);
    if (symbol != SYM_COUNT)
        return symbol;

    return SYM_OPERAND;
}

// Does the current token start an operand?
static bool starts_operand(const Parser *parser) {
    switch (parser->current_token.type) {
    case TOK_LITERAL:
    case TOK_IDENTIFIER:
    case TOK_KW_IF:
        return true;
    case TOK_KW_BOOLEAN:
        return parser->current_token.value != NULL &&
               (strcmp(parser->current_token.value, "true") == 0 ||
                strcmp(parser->current_token.value, "false") == 0);
    default:
        return false;
    }
}

// True if the last thing seen is an operand or a closing parenthesis
static bool after_operand(const ParserStack *stack) {
    ParserStackItem top;

    if (!parser_stack_top(stack, &top))
        return false;

    if (top.type == PARSER_STACK_NONTERMINAL)
        return true;

    if (top.type == PARSER_STACK_TERMINAL) {
        PrecSymbol symbol = item_symbol(&top);
        return symbol == SYM_OPERAND || symbol == SYM_RPAREN;
    }

    return false;
}

// Maps the current input token to a column of the precedence table.
// Any token that cannot continue the expression is SYM_END.
static PrecSymbol classify_input(const Parser *parser, const ParserStack *stack,
                                 int paren_depth) {
    enum token_type type = parser->current_token.type;
    PrecSymbol symbol;

    if (!after_operand(stack)) {
        if (type == TOK_PLUS || type == TOK_MINUS || type == TOK_NOT)
            return SYM_UNARY;

        if (starts_operand(parser))
            return SYM_OPERAND;
    }

    if (type == TOK_L_PARENTHESIS)
        return SYM_LPAREN;

    // A ')' without an open '(' belongs to the caller (e.g. a function call)
    if (type == TOK_R_PARENTHESIS)
        return paren_depth > 0 ? SYM_RPAREN : SYM_END;

    symbol = operator_symbol(type);
    if (symbol != SYM_COUNT)
        return symbol;

    return SYM_END;
}

// Shift: optionally insert a handle marker, then push the input symbol
static ErrorCode shift(Parser *parser, ParserStack *stack, PrecSymbol input,
                       bool insert_marker, int *paren_depth) {
    ErrorCode err;

    if (insert_marker && !parser_stack_insert_marker(stack))
        return ERR_INTERNAL;

    if (input == SYM_OPERAND) {
        ASTNode *operand = NULL;

        err = parse_term(parser, &operand);
        if (err != ERR_NONE)
            return err;

        if (!parser_stack_push_terminal_node(stack, TOK_IDENTIFIER, false,
                                             operand)) {
            ast_free(operand);
            return ERR_INTERNAL;
        }

        return ERR_NONE;
    }

    if (!parser_stack_push_terminal(stack, parser->current_token.type,
                                    input == SYM_UNARY))
        return ERR_INTERNAL;

    if (input == SYM_LPAREN)
        (*paren_depth)++;
    else if (input == SYM_RPAREN)
        (*paren_depth)--;

    return parser_advance(parser);
}

// Reduce: replace the handle after the last marker by one expression E
static ErrorCode reduce(ParserStack *stack) {
    ErrorCode err;
    ParserStackItem discarded;
    ASTNode *result = NULL;
    size_t marker;
    size_t count;
    ParserStackItem *handle;

    if (!parser_stack_last_marker_index(stack, &marker))
        return ERR_SYNTAX;

    count = stack->size - marker - 1;
    handle = &stack->items[marker + 1];

    if (count == 1 && handle[0].type == PARSER_STACK_TERMINAL &&
        item_symbol(&handle[0]) == SYM_OPERAND && handle[0].node != NULL) {
        // E -> operand
        result = handle[0].node;
        handle[0].node = NULL;

    } else if (count == 2 && handle[0].type == PARSER_STACK_TERMINAL &&
               handle[0].is_unary &&
               handle[1].type == PARSER_STACK_NONTERMINAL) {
        // E -> unary E
        result = ast_create(AST_UNARY_OP, get_operator_name(handle[0].token));
        if (result == NULL)
            return ERR_INTERNAL;

        err = ast_add_child(result, handle[1].node);
        if (err != ERR_NONE) {
            ast_free(result);
            return err;
        }

        handle[1].node = NULL;

    } else if (count == 3 && handle[0].type == PARSER_STACK_NONTERMINAL &&
               handle[1].type == PARSER_STACK_TERMINAL && !handle[1].is_unary &&
               is_binary_symbol(item_symbol(&handle[1])) &&
               handle[2].type == PARSER_STACK_NONTERMINAL) {
        // E -> E op E
        result = ast_create(AST_BINARY_OP, get_operator_name(handle[1].token));
        if (result == NULL)
            return ERR_INTERNAL;

        err = ast_add_child(result, handle[0].node);
        if (err != ERR_NONE) {
            ast_free(result);
            return err;
        }

        handle[0].node = NULL;

        err = ast_add_child(result, handle[2].node);
        if (err != ERR_NONE) {
            ast_free(result);
            return err;
        }

        handle[2].node = NULL;
	
	} else if (count == 2 && handle[0].type == PARSER_STACK_TERMINAL &&
               item_symbol(&handle[0]) == SYM_LPAREN &&
               handle[1].type == PARSER_STACK_TERMINAL &&
               item_symbol(&handle[1]) == SYM_RPAREN) {
        // E -> ( )  (Unit literal)
        result = ast_create(AST_LITERAL, "()");
        if (result == NULL)
            return ERR_INTERNAL;

    } else if (count == 3 && handle[0].type == PARSER_STACK_TERMINAL &&
               item_symbol(&handle[0]) == SYM_LPAREN &&
               handle[1].type == PARSER_STACK_NONTERMINAL &&
               handle[2].type == PARSER_STACK_TERMINAL &&
               item_symbol(&handle[2]) == SYM_RPAREN) {
        // E -> ( E )
        result = handle[1].node;
        handle[1].node = NULL;

    } else {
        // Handle does not match any rule
        return ERR_SYNTAX;
    }

    // Remove the handle and its marker; their subtrees were moved into result
    for (size_t i = 0; i < count + 1; i++)
        parser_stack_pop(stack, &discarded);

    if (!parser_stack_push_node(stack, result)) {
        ast_free(result);
        return ERR_INTERNAL;
    }

    return ERR_NONE;
}

// Member access after a parenthesized expression: (a + b).toString
static ErrorCode apply_member_access(Parser *parser, ParserStack *stack) {
    ErrorCode err;

    while (parser_check(parser, TOK_DOT)) {
        ASTNode *member;
        ParserStackItem *top;

        err = parser_advance(parser);
        if (err != ERR_NONE)
            return err;

        if (!parser_check(parser, TOK_IDENTIFIER))
            return ERR_SYNTAX;

        if (parser->current_token.value == NULL)
            return ERR_INTERNAL;

        if (stack->size == 0)
            return ERR_INTERNAL;

        top = &stack->items[stack->size - 1];
        if (top->type != PARSER_STACK_NONTERMINAL)
            return ERR_INTERNAL;

        member = ast_create(AST_MEMBER_ACCESS, parser->current_token.value);
        if (member == NULL)
            return ERR_INTERNAL;

        err = parser_advance(parser);
        if (err != ERR_NONE) {
            ast_free(member);
            return err;
        }

        err = ast_add_child(member, top->node);
        if (err != ERR_NONE) {
            ast_free(member);
            return err;
        }

        top->node = member;
    }

    return ERR_NONE;
}

// Main loop of the precedence syntax analysis
static ErrorCode parse_expression_table(Parser *parser, ASTNode **node) {
    ErrorCode err = ERR_NONE;
    ParserStack stack;
    int paren_depth = 0;

    *node = NULL;

    if (!parser_stack_init(&stack))
        return ERR_INTERNAL;

    // Bottom of the stack: the end marker $
    if (!parser_stack_push_terminal(&stack, TOK_EOF, false)) {
        parser_stack_free(&stack);
        return ERR_INTERNAL;
    }

    while (true) {
        ParserStackItem top_item;
        PrecSymbol input;
        PrecSymbol top;

        // Member access directly after ')' applies to the whole (E)
        if (parser_check(parser, TOK_DOT) &&
            parser_stack_top(&stack, &top_item) &&
            top_item.type == PARSER_STACK_TERMINAL &&
            item_symbol(&top_item) == SYM_RPAREN) {

            err = reduce(&stack);
            if (err != ERR_NONE)
                goto cleanup;

            err = apply_member_access(parser, &stack);
            if (err != ERR_NONE)
                goto cleanup;

            continue;
        }

        input = classify_input(parser, &stack, paren_depth);

        if (!parser_stack_top_terminal(&stack, &top_item)) {
            err = ERR_INTERNAL;
            goto cleanup;
        }

        top = item_symbol(&top_item);

        switch (prec_table[top][input]) {
        case '<':
            err = shift(parser, &stack, input, true, &paren_depth);
            if (err != ERR_NONE)
                goto cleanup;
            break;

        case '=':
            err = shift(parser, &stack, input, false, &paren_depth);
            if (err != ERR_NONE)
                goto cleanup;
            break;

        case '>':
            err = reduce(&stack);
            if (err != ERR_NONE)
                goto cleanup;
            break;

        case 'A':
            // Success only for the stack "$ E"
            if (stack.size != 2 ||
                stack.items[1].type != PARSER_STACK_NONTERMINAL) {
                err = ERR_SYNTAX;
                goto cleanup;
            }

            *node = stack.items[1].node;
            stack.items[1].node = NULL;
            err = ERR_NONE;
            goto cleanup;

        default:
            err = ERR_SYNTAX;
            goto cleanup;
        }
    }

cleanup:
    parser_stack_free_nodes(&stack);
    parser_stack_free(&stack);
    return err;
}

// Public expression parser
ErrorCode parse_expression(Parser *parser, ASTNode **node) {
    if (parser == NULL || node == NULL)
        return ERR_INTERNAL;

    *node = NULL;

    return parse_expression_table(parser, node);
}

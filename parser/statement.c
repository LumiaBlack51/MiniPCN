#include "parser/rules.h"

Status parse_block(ParserState *state, CstNode **out)
{
    CstNode *block = cst_create("Block", parser_position(state));
    Status status = cst_expect(state, block, TOK_LBRACE, "expected '{' to start block");
    if (status == STATUS_OK)
    {
        status = parse_child(state, block, parse_block_body);
    }
    if (status == STATUS_OK)
    {
        status = cst_expect(state, block, TOK_RBRACE, "expected '}' after block body");
    }
    return finish_rule(block, out, status);
}

static Status parse_expression_statement(ParserState *state, CstNode **out)
{
    CstNode *node = cst_create("ExpressionStatement", parser_position(state));
    Status status = parse_child(state, node, parse_expression_cst);
    if (status == STATUS_OK)
    {
        status = cst_expect(state, node, TOK_SEMICOLON, "expected ';' after expression");
    }
    return finish_rule(node, out, status);
}

/* The parentheses and expression are direct children of the enclosing rule. */
static Status append_condition(ParserState *state, CstNode *parent)
{
    Status status = cst_expect(state, parent, TOK_LPAREN, "expected '(' before condition");
    if (status == STATUS_OK)
    {
        status = parse_child(state, parent, parse_expression_cst);
    }
    if (status == STATUS_OK)
    {
        status = cst_expect(state, parent, TOK_RPAREN, "expected ')' after condition");
    }
    return status;
}

static Status append_conditional_block(ParserState *state, CstNode *parent, TokenType keyword)
{
    Status status = cst_expect(state, parent, keyword, "expected control keyword");
    if (status == STATUS_OK)
    {
        status = append_condition(state, parent);
    }
    if (status == STATUS_OK)
    {
        status = parse_child(state, parent, parse_block);
    }
    return status;
}

static Status parse_if_tail(ParserState *state, CstNode **out)
{
    CstNode *tail = cst_create("IfTail", parser_position(state));
    Status status = STATUS_OK;
    if (parser_check(state, TOK_ELIF))
    {
        status = append_conditional_block(state, tail, TOK_ELIF);
        if (status == STATUS_OK)
        {
            status = parse_child(state, tail, parse_if_tail);
        }
    }
    else if (parser_check(state, TOK_ELSE))
    {
        status = cst_expect(state, tail, TOK_ELSE, "expected else");
        if (status == STATUS_OK)
        {
            status = parse_child(state, tail, parse_block);
        }
    }
    return finish_rule(tail, out, status);
}

static Status parse_if_statement(ParserState *state, CstNode **out)
{
    CstNode *node = cst_create("Ifstatement", parser_position(state));
    Status status = append_conditional_block(state, node, TOK_IF);
    if (status == STATUS_OK)
    {
        status = parse_child(state, node, parse_if_tail);
    }
    return finish_rule(node, out, status);
}

static Status parse_while_statement(ParserState *state, CstNode **out)
{
    CstNode *node = cst_create("WhileStatement", parser_position(state));
    Status status = append_conditional_block(state, node, TOK_WHILE);
    return finish_rule(node, out, status);
}

static Status parse_do_while_statement(ParserState *state, CstNode **out)
{
    CstNode *node = cst_create("DoWhileStatement", parser_position(state));
    Status status = cst_expect(state, node, TOK_DO, "expected do");
    if (status == STATUS_OK)
    {
        status = parse_child(state, node, parse_block);
    }
    if (status == STATUS_OK)
    {
        status = cst_expect(state, node, TOK_WHILE, "expected while after do block");
    }
    if (status == STATUS_OK)
    {
        status = append_condition(state, node);
    }
    if (status == STATUS_OK)
    {
        status = cst_expect(state, node, TOK_SEMICOLON, "expected ';' after do-while");
    }
    return finish_rule(node, out, status);
}

static Status parse_for_statement(ParserState *state, CstNode **out)
{
    CstNode *node = cst_create("ForStatement", parser_position(state));
    Status status = cst_expect(state, node, TOK_FOR, "expected for");
    if (status == STATUS_OK)
    {
        status = cst_expect(state, node, TOK_LPAREN, "expected '(' after for");
    }
    for (int clause = 0; clause < 3 && status == STATUS_OK; ++clause)
    {
        status = parse_child(state, node, parse_expression_cst);
        if (status == STATUS_OK && clause < 2)
        {
            status = cst_expect(state, node, TOK_SEMICOLON, "expected ';' between for clauses");
        }
    }
    if (status == STATUS_OK)
    {
        status = cst_expect(state, node, TOK_RPAREN, "expected ')' after for clauses");
    }
    if (status == STATUS_OK)
    {
        status = parse_child(state, node, parse_block);
    }
    return finish_rule(node, out, status);
}

static Status parse_break_statement(ParserState *state, CstNode **out)
{
    CstNode *node = cst_create("BreakStatement", parser_position(state));
    Status status = cst_expect(state, node, TOK_BREAK, "expected break");
    if (status == STATUS_OK)
    {
        status = cst_expect(state, node, TOK_SEMICOLON, "expected ';' after break");
    }
    return finish_rule(node, out, status);
}

static Status parse_return_value(ParserState *state, CstNode **out)
{
    CstNode *value = cst_create("ReturnValue", parser_position(state));
    Status status = STATUS_OK;
    if (!parser_check(state, TOK_SEMICOLON))
    {
        status = parse_child(state, value, parse_expression_cst);
    }
    return finish_rule(value, out, status);
}

static Status parse_return_statement(ParserState *state, CstNode **out)
{
    CstNode *node = cst_create("ReturnStatement", parser_position(state));
    Status status = cst_expect(state, node, TOK_RETURN, "expected return");
    if (status == STATUS_OK)
    {
        status = parse_child(state, node, parse_return_value);
    }
    if (status == STATUS_OK)
    {
        status = cst_expect(state, node, TOK_SEMICOLON, "expected ';' after return");
    }
    return finish_rule(node, out, status);
}

Status parse_statement_cst(ParserState *state, CstNode **out)
{
    CstNode *node = cst_create("Statement", parser_position(state));
    Status status;
    TokenType type = parser_peek(state)->type;
    switch (type)
    {
        case TOK_IF:
            status = parse_child(state, node, parse_if_statement);
            break;
        case TOK_WHILE:
            status = parse_child(state, node, parse_while_statement);
            break;
        case TOK_FOR:
            status = parse_child(state, node, parse_for_statement);
            break;
        case TOK_DO:
            status = parse_child(state, node, parse_do_while_statement);
            break;
        case TOK_LBRACE:
            status = parse_child(state, node, parse_block);
            break;
        case TOK_BREAK:
            status = parse_child(state, node, parse_break_statement);
            break;
        case TOK_RETURN:
            status = parse_child(state, node, parse_return_statement);
            break;
        case TOK_SEMICOLON:
            status = cst_expect(state, node, TOK_SEMICOLON, "expected ';'");
            break;
        default:
            if (starts_expression(type))
            {
                status = parse_child(state, node, parse_expression_statement);
            }
            else
            {
                status = diagnostic_set(&state->diag, DIAG_SYNTAX, parser_position(state),
                                        "expected a statement");
            }
    }
    return finish_rule(node, out, status);
}

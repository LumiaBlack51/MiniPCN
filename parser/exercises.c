#include "parser.h"
#include "parser/rules.h"

Status parse_call_index(ParserState *state, CstNode **out)
{
    const Token *current = parser_peek(state);
    const TokenType type = current->type;
    Status status;
    CstNode *top = cst_create("CALLINDEX", parser_position(state));
    if (selects_index(type))
    {
        status = parse_child(state, top, parse_index);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
    }
    else if (type == TOK_LPAREN)
    {
        status = cst_expect(state, top, TOK_LPAREN, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = parse_child(state, top, parse_arg_list);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = cst_expect(state, top, TOK_RPAREN, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
    }
    else
    {
        cst_destroy(top);
        return STATUS_ERROR;
    }
    *out = top;
    return status;
}

Status parse_index(ParserState *state, CstNode **out)
{
    const Token *current = parser_peek(state);
    const TokenType type = current->type;
    Status status;
    CstNode *top = cst_create("Index", parser_position(state));
    if (type == TOK_LBRACKET)
    {
        status = cst_expect(state, top, TOK_LBRACKET, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = parse_child(state, top, parse_expression_cst);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = cst_expect(state, top, TOK_RBRACKET, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = parse_child(state, top, parse_rest_index);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
    }else if (follows_index(type))
    {
        status = STATUS_OK;
    }else
    {
        cst_destroy(top);
        return STATUS_ERROR;
    }
    *out = top;
    return status;
}

Status parse_rest_term(ParserState *state, CstNode **out)
{
    return parse_binary_tail(state, out, "RestTerm", additive_operator, parse_term,
                             follows_rest_term);
}

Status parse_assign_tail(ParserState *state, CstNode **out)
{
    CstNode *tail = cst_create("AssignTail", parser_position(state));
    TokenType type = parser_peek(state)->type;
    Status status = STATUS_OK;
    if (type == TOK_ASSIGN)
    {
        status = cst_expect(state, tail, TOK_ASSIGN, "expected '='");
        if (status == STATUS_OK)
        {
            status = parse_child(state, tail, parse_expression_cst);
        }
    }
    else if (!ends_expression(type))
    {
        status = diagnostic_set(&state->diag, DIAG_SYNTAX, parser_position(state),
                                "unexpected token after expression");
    }
    return finish_rule(tail, out, status);
}

Status parse_block_body(ParserState *state, CstNode **out)
{
    CstNode *root = cst_create("BlockBody", parser_position(state));
    CstNode *body = root;
    TokenType type = parser_peek(state)->type;
    while (type != TOK_RBRACE)
    {
        Status status;
        if (starts_declaration(type))
        {
            status = parse_child(state, body, parse_declaration_cst);
        }
        else if (starts_statement(type))
        {
            status = parse_child(state, body, parse_statement_cst);
        }
        else
        {
            status = diagnostic_set(&state->diag, DIAG_SYNTAX, parser_position(state),
                                    "expected declaration, statement or '}'");
        }
        if (status != STATUS_OK)
        {
            return finish_rule(root, out, status);
        }
        CstNode *next = cst_create("BlockBody", parser_position(state));
        cst_add(body, next);
        body = next;
        type = parser_peek(state)->type;
    }
    return finish_rule(root, out, STATUS_OK);
}

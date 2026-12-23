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
    CstNode *top = cst_create("INDEX", parser_position(state));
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
    (void)state;
    (void)out;
    /* TODO: RestTerm */
    return STATUS_NOT_IMPLEMENTED;
}

Status parse_assign_tail(ParserState *state, CstNode **out)
{
    (void)state;
    (void)out;
    /* TODO: AssignTail */
    return STATUS_NOT_IMPLEMENTED;
}

Status parse_block_body(ParserState *state, CstNode **out)
{
    (void)state;
    (void)out;
    /* TODO: BlockBody */
    return STATUS_NOT_IMPLEMENTED;
}

#include "parser/rules.h"

Status parse_call_index(ParserState *state, CstNode **out)
{
    const Token *current = parser_peek(state);
    const TokenType type = current->type;
    Status status;
    CstNode *top = cst_create("CallIndex", parser_position(state));
    if (selects_index(type))
    {
        parse_child(state, top, parse_index);

    }

}

Status parse_index(ParserState *state, CstNode **out)
{
    (void)state;
    (void)out;
    /* TODO: Index */
    return STATUS_NOT_IMPLEMENTED;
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

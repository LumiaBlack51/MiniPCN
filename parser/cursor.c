#include "parser/cursor.h"

#include <assert.h>

void parser_init(ParserState *state, const List *tokens)
{
    assert(list_size(tokens) > 0);
    *state = (ParserState){.current = list_first(tokens)};
}

void parser_destroy(ParserState *state)
{
    tree_destroy(state->root);
    diagnostic_clear(&state->diag);
    *state = (ParserState){0};
}

Location parser_position(const ParserState *state)
{
    return parser_peek(state)->at;
}

bool parser_eof(const ParserState *state)
{
    return parser_check(state, TOK_EOF);
}

const Token *parser_peek(const ParserState *state)
{
    return list_item(state->current);
}

const Token *parser_peek_next(const ParserState *state)
{
    return list_item(list_next(state->current));
}

const Token *parser_advance(ParserState *state)
{
    const Token *token = parser_peek(state);
    if (!parser_eof(state))
    {
        state->current = list_next(state->current);
        assert(state->current);
    }
    return token;
}

bool parser_check(const ParserState *state, TokenType type)
{
    return parser_peek(state)->type == type;
}

bool parser_match(ParserState *state, TokenType type)
{
    if (!parser_check(state, type))
    {
        return false;
    }
    parser_advance(state);
    return true;
}

Status parser_expect(ParserState *state, TokenType type, const char *message)
{
    if (parser_match(state, type))
    {
        return STATUS_OK;
    }
    return diagnostic_set(&state->diag, DIAG_SYNTAX, parser_position(state), message);
}

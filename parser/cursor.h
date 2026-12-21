#ifndef MINIPCN_PARSER_CURSOR_H
#define MINIPCN_PARSER_CURSOR_H

#include "common/token.h"
#include "common/tree.h"

/* A cursor borrowing the token list. Owns root and the first diagnostic. */
typedef struct
{
    const ListNode *current;
    TreeNode *root;
    Diagnostic diag;
} ParserState;

/* Initialize fresh state over a borrowed list ending in one explicit TOK_EOF. */
void parser_init(ParserState *state, const List *tokens);
/* Release the owned tree and diagnostic. Tokens remain caller-owned. */
void parser_destroy(ParserState *state);
/* Return the current token's position, including the EOF position. */
Location parser_position(const ParserState *state);
/* Return whether the current token is TOK_EOF. */
bool parser_eof(const ParserState *state);
/* Return the borrowed current token without moving. */
const Token *parser_peek(const ParserState *state);
/* Return the borrowed following token, or NULL at EOF. */
const Token *parser_peek_next(const ParserState *state);
/* Return the borrowed current token and advance, staying on EOF at end. */
const Token *parser_advance(ParserState *state);
/* Compare the current token with type without moving. */
bool parser_check(const ParserState *state, TokenType type);
/* Advance on a match and return true. Matching EOF leaves it current. */
bool parser_match(ParserState *state, TokenType type);
/* Require type and advance on success, or record a syntax error without moving. */
Status parser_expect(ParserState *state, TokenType type, const char *message);

#endif

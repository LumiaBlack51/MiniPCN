#ifndef MINIPCN_LOOKAHEAD_H
#define MINIPCN_LOOKAHEAD_H

#include "common/token.h"

/* These predicates classify a single lookahead token without moving the cursor. */

/* FIRST(Declaration) and FIRST(BaseType). */
static inline bool starts_declaration(TokenType type)
{
    return type == TOK_NUM || type == TOK_CHAR || type == TOK_STRING;
}

static inline bool starts_top_level(TokenType type)
{
    return starts_declaration(type) || type == TOK_VOID;
}

static inline bool starts_expression(TokenType type)
{
    return type == TOK_ID || type == TOK_LPAREN || type == TOK_MINUS || type == TOK_INTEGER ||
           type == TOK_RATIONAL || type == TOK_CHARACTER || type == TOK_STRING_LITERAL;
}

/* BlockBody can start a statement with an expression, keyword, block or empty statement. */
static inline bool starts_statement(TokenType type)
{
    return starts_expression(type) || type == TOK_IF || type == TOK_WHILE || type == TOK_DO ||
           type == TOK_FOR || type == TOK_BREAK || type == TOK_RETURN || type == TOK_LBRACE ||
           type == TOK_SEMICOLON;
}

static inline bool multiplicative_operator(TokenType type)
{
    return type == TOK_STAR || type == TOK_SLASH || type == TOK_INT_DIV;
}

static inline bool additive_operator(TokenType type)
{
    return type == TOK_PLUS || type == TOK_MINUS;
}

static inline bool relational_operator(TokenType type)
{
    return type == TOK_LT || type == TOK_LE || type == TOK_GT || type == TOK_GE;
}

static inline bool equality_operator(TokenType type)
{
    return type == TOK_EQ || type == TOK_NE;
}

/* FOLLOW(AssignTail). Standalone expression tests also end at EOF. */
static inline bool ends_expression(TokenType type)
{
    return type == TOK_RPAREN || type == TOK_RBRACKET || type == TOK_COMMA ||
           type == TOK_SEMICOLON || type == TOK_EOF;
}

static inline bool follows_equality(TokenType type)
{
    return type == TOK_ASSIGN || ends_expression(type);
}

static inline bool follows_logic(TokenType type)
{
    return equality_operator(type) || follows_equality(type);
}

/* FOLLOW(RestTerm) = FOLLOW(Relation). */
static inline bool follows_rest_term(TokenType type)
{
    return relational_operator(type) || follows_logic(type);
}

static inline bool follows_term(TokenType type)
{
    return additive_operator(type) || follows_rest_term(type);
}

/* Index, RestIndex and CALLINDEX share the same FOLLOW set. */
static inline bool follows_index(TokenType type)
{
    return multiplicative_operator(type) || follows_term(type);
}

/* SELECT(CALLINDEX -> Index) includes '[' and the empty Index alternative. */
static inline bool selects_index(TokenType type)
{
    return type == TOK_LBRACKET || follows_index(type);
}

#endif

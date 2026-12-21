#ifndef MINIPCN_TOKEN_H
#define MINIPCN_TOKEN_H

#include "common/base.h"
#include "common/list.h"

/* Lexical categories. TOK_EQ is equality, TOK_ASSIGN is assignment. */
typedef enum
{
    TOK_ID,
    TOK_INTEGER,
    TOK_RATIONAL,
    TOK_CHARACTER,
    TOK_STRING_LITERAL,
    TOK_NUM,
    TOK_CHAR,
    TOK_STRING,
    TOK_VOID,
    TOK_IF,
    TOK_ELIF,
    TOK_ELSE,
    TOK_WHILE,
    TOK_DO,
    TOK_FOR,
    TOK_BREAK,
    TOK_RETURN,
    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_SLASH,
    TOK_INT_DIV,
    TOK_LT,
    TOK_LE,
    TOK_GT,
    TOK_GE,
    TOK_EQ,
    TOK_NE,
    TOK_ASSIGN,
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACKET,
    TOK_RBRACKET,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_SEMICOLON,
    TOK_COMMA,
    TOK_EOF
} TokenType;

/* A source token owns its raw spelling and borrows at.file. */
typedef struct
{
    TokenType type;
    char *lexeme;
    Location at;
} Token;

/* Return a new owned token by copying a NUL-terminated spelling. */
Token *token_create(TokenType type, const char *lexeme, Location at);
/* Release a token (also usable as a list destructor). NULL is safe. */
void token_destroy(void *item);
/* Return a static display name for a valid category. */
const char *token_type_name(TokenType type);
/* Return a new list taking ownership of each appended Token. */
List *token_list_create(void);
/* Print tokens with locations to borrowed out in list order. */
void token_list_print(FILE *out, const List *tokens);

#endif

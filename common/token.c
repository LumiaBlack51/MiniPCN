#include "common/token.h"

#include <stdlib.h>

Token *token_create(TokenType type, const char *lexeme, Location at)
{
    Token *token = mem_alloc(1, sizeof(*token));
    *token = (Token){type, str_copy(lexeme), at};
    return token;
}

void token_destroy(void *item)
{
    Token *token = item;
    if (token)
    {
        free(token->lexeme);
        free(token);
    }
}

const char *token_type_name(TokenType type)
{
    static const char *const names[] = {
        [TOK_ID] = "TOK_ID",
        [TOK_INTEGER] = "TOK_INTEGER",
        [TOK_RATIONAL] = "TOK_RATIONAL",
        [TOK_CHARACTER] = "TOK_CHARACTER",
        [TOK_STRING_LITERAL] = "TOK_STRING_LITERAL",
        [TOK_NUM] = "TOK_NUM",
        [TOK_CHAR] = "TOK_CHAR",
        [TOK_STRING] = "TOK_STRING",
        [TOK_VOID] = "TOK_VOID",
        [TOK_IF] = "TOK_IF",
        [TOK_ELIF] = "TOK_ELIF",
        [TOK_ELSE] = "TOK_ELSE",
        [TOK_WHILE] = "TOK_WHILE",
        [TOK_DO] = "TOK_DO",
        [TOK_FOR] = "TOK_FOR",
        [TOK_BREAK] = "TOK_BREAK",
        [TOK_RETURN] = "TOK_RETURN",
        [TOK_PLUS] = "TOK_PLUS",
        [TOK_MINUS] = "TOK_MINUS",
        [TOK_STAR] = "TOK_STAR",
        [TOK_SLASH] = "TOK_SLASH",
        [TOK_INT_DIV] = "TOK_INT_DIV",
        [TOK_LT] = "TOK_LT",
        [TOK_LE] = "TOK_LE",
        [TOK_GT] = "TOK_GT",
        [TOK_GE] = "TOK_GE",
        [TOK_EQ] = "TOK_EQ",
        [TOK_NE] = "TOK_NE",
        [TOK_ASSIGN] = "TOK_ASSIGN",
        [TOK_LPAREN] = "TOK_LPAREN",
        [TOK_RPAREN] = "TOK_RPAREN",
        [TOK_LBRACKET] = "TOK_LBRACKET",
        [TOK_RBRACKET] = "TOK_RBRACKET",
        [TOK_LBRACE] = "TOK_LBRACE",
        [TOK_RBRACE] = "TOK_RBRACE",
        [TOK_SEMICOLON] = "TOK_SEMICOLON",
        [TOK_COMMA] = "TOK_COMMA",
        [TOK_EOF] = "TOK_EOF",
    };
    return names[type];
}

List *token_list_create(void)
{
    return list_create(token_destroy);
}

void token_list_print(FILE *out, const List *tokens)
{
    for (const ListNode *it = list_first(tokens); it; it = list_next(it))
    {
        const Token *token = list_item(it);
        fprintf(out, "%s:%zu:%zu  %-18s %s\n", token->at.file, token->at.line, token->at.column,
                token_type_name(token->type), token->lexeme);
    }
}

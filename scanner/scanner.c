#include "scanner/scanner.h"

#include "tests/fixtures.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

Status scanner_run(ScannerState *state)
{
    while (true)
    {
        scanner_trivia(state);
        int c = scanner_peek(state);

        if (c == EOF)
        {
            list_append(state->tokens, token_create(TOK_EOF, "", state->at));
            return STATUS_OK;
        }

        if (isdigit(c))
        {
            if (scanner_number(state) == STATUS_ERROR)
                return STATUS_ERROR;
        }else if (isalpha(c) || c == '_')
        {
            if (scanner_identifier(state) == STATUS_ERROR)
                return STATUS_ERROR;
        }else if (c == '\'')
        {
            if (scanner_character(state) == STATUS_ERROR)
                return STATUS_ERROR;
        }else if (c == '\"')
        {
            if (scanner_string(state) == STATUS_ERROR)
                return STATUS_ERROR;
        }else
        {
            if (scanner_operator(state) == STATUS_ERROR)
                return STATUS_ERROR;
        }
    }
}

Status scanner_keyword(ScannerState *state, const char *word, TokenType *out)
{
    (void)state;
    if (!state || !word || !out)
    {
        return STATUS_ERROR;
    }

    if (strcmp(word, "num") == 0)
    {
        *out = TOK_NUM;
    }
    else if (strcmp(word, "char") == 0)
    {
        *out = TOK_CHAR;
    }
    else if (strcmp(word, "string") == 0)
    {
        *out = TOK_STRING;
    }
    else if (strcmp(word, "void") == 0)
    {
        *out = TOK_VOID;
    }
    else if (strcmp(word, "if") == 0)
    {
        *out = TOK_IF;
    }
    else if (strcmp(word, "elif") == 0)
    {
        *out = TOK_ELIF;
    }
    else if (strcmp(word, "else") == 0)
    {
        *out = TOK_ELSE;
    }
    else if (strcmp(word, "while") == 0)
    {
        *out = TOK_WHILE;
    }
    else if (strcmp(word, "do") == 0)
    {
        *out = TOK_DO;
    }
    else if (strcmp(word, "for") == 0)
    {
        *out = TOK_FOR;
    }
    else if (strcmp(word, "break") == 0)
    {
        *out = TOK_BREAK;
    }
    else if (strcmp(word, "return") == 0)
    {
        *out = TOK_RETURN;
    }
    else
    {
        *out = TOK_ID;
    }

    return STATUS_OK;
}

Status scanner_identifier(ScannerState *state)
{
    Location start_location = scanner_position(state);
    size_t start = state->offset;
    int c = scanner_peek(state);
    if (c != '_' && !isalpha(c))
    {
        return STATUS_ERROR;
    }

    while (c == '_' || isalnum(c))
    {
        scanner_advance(state);
        c = scanner_peek(state);
    }

    size_t length = state->offset - start;
    char* res = malloc(length+1);
    if (!res)
    {
        return STATUS_ERROR;
    }
    memcpy(res, state->source+start, length);
    res[length] = '\0';

    TokenType type;
    scanner_keyword(state, res, &type);
    list_append(state->tokens, token_create(type, res, start_location));
    free(res);
    return STATUS_OK;
}

Status scanner_number(ScannerState *state)
{
    Location start_location = scanner_position(state);
    size_t start = state->offset;
    int c = scanner_peek(state);
    if (!isdigit(c))
        return STATUS_ERROR;

    bool isfraction = false;
    while (isdigit(c))
    {
        scanner_advance(state);
        c = scanner_peek(state);
        if (c == '|')
        {
            isfraction = true;
            scanner_advance(state);
            c = scanner_peek(state);
            break;
        }
    }
    if (isfraction)
    {
        if (!isdigit(c))
            return STATUS_ERROR;
        while (isdigit(c))
        {
            scanner_advance(state);
            c = scanner_peek(state);
        }
    }

    if (isalpha(c) || c == '_')
        return STATUS_ERROR;

    size_t length = state->offset - start;
    char* res = malloc(length+1);
    if (!res)
    {
        return STATUS_ERROR;
    }
    memcpy(res, state->source+start, length);
    res[length] = '\0';

    if (!isfraction)
        list_append(state->tokens, token_create(TOK_INTEGER, res, start_location));
    else
        list_append(state->tokens, token_create(TOK_RATIONAL, res, start_location));
    free(res);
    return STATUS_OK;
}

Status scanner_character(ScannerState *state)
{
    Location start_location = scanner_position(state);
    size_t start = state->offset;
    int c = scanner_peek(state);
    if (c != '\'')
        return STATUS_ERROR;

    scanner_advance(state);
    c = scanner_peek(state);
    if (c == '\\')
    {
        scanner_advance(state);
        c = scanner_peek(state);
        if (c == 'n' || c == 't' || c == 'r' || c == '0' || c == '\'' || c == '\"' || c == '\\')
        {
            scanner_advance(state);
        }else
        {
            return STATUS_ERROR;
        }
    }else if (c == '\'' || c == '\n' || c =='\r')
    {
        return STATUS_ERROR;
    }else
    {
        scanner_advance(state);
    }

    if (scanner_peek(state) != '\'')
    {
        return STATUS_ERROR;
    }
    scanner_advance(state);

    size_t length = state->offset - start;
    char* res = malloc(length+1);
    if (!res)
    {
        return STATUS_ERROR;
    }
    memcpy(res, state->source+start, length);
    res[length] = '\0';

    list_append(state->tokens, token_create(TOK_CHARACTER, res, start_location));
    free(res);
    return STATUS_OK;
}

Status scanner_string(ScannerState *state)
{
    Location start_location = scanner_position(state);
    size_t start = state->offset;
    int c = scanner_peek(state);
    if (c != '\"')
        return STATUS_ERROR;

    scanner_advance(state);
    c = scanner_peek(state);

    while (true)
    {
        if (c == '\"')
        {
            scanner_advance(state);
            break;
        }

        if (c == '\\')
        {
            scanner_advance(state);
            c = scanner_peek(state);
            if (c == 'n' || c == 't' || c == 'r' || c == '0' || c == '\'' || c == '\"' || c == '\\')
            {
                scanner_advance(state);
                c = scanner_peek(state);
            }else
            {
                return STATUS_ERROR;
            }
        }else if (c == '\n' || c =='\r' || c ==EOF)
            return STATUS_ERROR;
        else
        {
            scanner_advance(state);
            c = scanner_peek(state);
        }
    }

    size_t length = state->offset - start;
    char* res = malloc(length+1);
    if (!res)
    {
        return STATUS_ERROR;
    }
    memcpy(res, state->source+start, length);
    res[length] = '\0';

    list_append(state->tokens, token_create(TOK_STRING_LITERAL, res, start_location));
    free(res);
    return STATUS_OK;
}

Status scanner_trivia(ScannerState *state)
{
    int c = scanner_peek(state);
    while (true)
    {
        if (isspace(c))
        {
            scanner_advance(state);
            c = scanner_peek(state);
        }else if (c == '#')
        {
            while (c != '\n' && c != '\r' && c != EOF)
            {
                scanner_advance(state);
                c = scanner_peek(state);
            }
        }else if (c == EOF)
        {
            break;
        }
        else
            break;
    }
    return STATUS_OK;
}

Status scanner_operator(ScannerState *state)
{
    Location start_location = scanner_position(state);
    size_t start = state->offset;
    int c = scanner_peek(state);

    TokenType type;
    switch (c)
    {
        case '+':
            type = TOK_PLUS;
            break;
        case '-':
            type = TOK_MINUS;
            break;
        case '*':
            type = TOK_STAR;
            break;
        case '/':
            type = TOK_SLASH;
            if (scanner_peek_next(state) == '/')
            {
                scanner_advance(state);
                type = TOK_INT_DIV;
            }
            break;
        case '<':
            type = TOK_LT;
            if (scanner_peek_next(state) == '=')
            {
                scanner_advance(state);
                type = TOK_LE;
            }
            break;
        case '>':
            type = TOK_GT;
            if (scanner_peek_next(state) == '=')
            {
                scanner_advance(state);
                type = TOK_GE;
            }
            break;
        case '=':
            type = TOK_ASSIGN;
            if (scanner_peek_next(state) == '=')
            {
                scanner_advance(state);
                type = TOK_EQ;
            }
            break;
        case '!':
            if (scanner_peek_next(state) != '=')
            {
                return STATUS_ERROR;
            }
            scanner_advance(state);
            type = TOK_NE;
            break;
        case '(':
            type = TOK_LPAREN;
            break;
        case ')':
            type = TOK_RPAREN;
            break;
        case '[':
            type = TOK_LBRACKET;
            break;
        case ']':
            type = TOK_RBRACKET;
            break;
        case '{':
            type = TOK_LBRACE;
            break;
        case '}':
            type = TOK_RBRACE;
            break;
        case ';':
            type = TOK_SEMICOLON;
            break;
        case ',':
            type = TOK_COMMA;
            break;
        default:
            return STATUS_ERROR;
    }

    scanner_advance(state);
    size_t length = state->offset - start;
    char* res = malloc(length+1);
    if (!res)
    {
        return STATUS_ERROR;
    }
    memcpy(res, state->source+start, length);
    res[length] = '\0';

    list_append(state->tokens, token_create(type, res, start_location));
    free(res);
    return STATUS_OK;
}

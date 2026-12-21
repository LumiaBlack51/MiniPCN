#include "scanner/cursor.h"

void scanner_init(ScannerState *state, const char *file, const char *source, size_t length)
{
    *state = (ScannerState){
        .source = source, .length = length, .at = {file, 1, 1}, .tokens = token_list_create()};
}

void scanner_destroy(ScannerState *state)
{
    list_destroy(state->tokens);
    diagnostic_clear(&state->diag);
    *state = (ScannerState){0};
}

Location scanner_position(const ScannerState *state)
{
    return state->at;
}

bool scanner_eof(const ScannerState *state)
{
    return state->offset >= state->length;
}

int scanner_peek(const ScannerState *state)
{
    return scanner_eof(state) ? EOF : (unsigned char)state->source[state->offset];
}

int scanner_peek_next(const ScannerState *state)
{
    if (state->length - state->offset < 2)
    {
        return EOF;
    }
    return (unsigned char)state->source[state->offset + 1];
}

int scanner_advance(ScannerState *state)
{
    int ch = scanner_peek(state);
    if (ch == EOF)
    {
        return EOF;
    }
    state->offset++;
    if (ch == '\n')
    {
        state->at.line++;
        state->at.column = 1;
    }
    else
    {
        state->at.column++;
    }
    return ch;
}

bool scanner_check(const ScannerState *state, int ch)
{
    return scanner_peek(state) == ch;
}

bool scanner_match(ScannerState *state, int ch)
{
    if (ch == EOF || !scanner_check(state, ch))
    {
        return false;
    }
    scanner_advance(state);
    return true;
}

Status scanner_expect(ScannerState *state, int ch, const char *message)
{
    if (scanner_match(state, ch))
    {
        return STATUS_OK;
    }
    return diagnostic_set(&state->diag, DIAG_LEXICAL, state->at, message);
}

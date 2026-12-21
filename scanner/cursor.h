#ifndef MINIPCN_SCANNER_CURSOR_H
#define MINIPCN_SCANNER_CURSOR_H

#include "common/token.h"

/* A byte cursor borrowing source and file, owning tokens and the first error. */
typedef struct
{
    const char *source;
    size_t length;
    size_t offset;
    Location at;
    List *tokens;
    Diagnostic diag;
} ScannerState;

/* Initialize fresh state at 1:1 over length bytes. No scanning is performed. */
void scanner_init(ScannerState *state, const char *file, const char *source, size_t length);
/* Release state-owned data. The caller retains the source buffer. */
void scanner_destroy(ScannerState *state);
/* Return the next byte's position or the end position. */
Location scanner_position(const ScannerState *state);
/* Return whether the cursor has reached the end of the buffer. */
bool scanner_eof(const ScannerState *state);
/* Return the current unsigned byte or EOF without consuming it. */
int scanner_peek(const ScannerState *state);
/* Return the following unsigned byte or EOF without consuming it. */
int scanner_peek_next(const ScannerState *state);
/* Consume one byte and update position. Return that byte or EOF at end. */
int scanner_advance(ScannerState *state);
/* Return whether the current byte equals ch, including EOF. */
bool scanner_check(const ScannerState *state, int ch);
/* Consume a matching byte and return true, or leave the cursor unchanged. */
bool scanner_match(ScannerState *state, int ch);
/* Require and consume ch, or copy message as a lexical error without moving. */
Status scanner_expect(ScannerState *state, int ch, const char *message);

#endif

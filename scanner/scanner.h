#ifndef MINIPCN_SCANNER_H
#define MINIPCN_SCANNER_H

#include "scanner/cursor.h"

/* All inputs and state are borrowed unless a transfer is stated.
 * Only STATUS_OK permits reading outputs. Source errors return STATUS_ERROR
 * with a stage diagnostic. Unfinished routines return STATUS_NOT_IMPLEMENTED. */

/* Scan fresh state. On success state owns tokens through explicit EOF. */
Status scanner_run(ScannerState *state);

/* Classify a borrowed whole spelling into *out, including non-keyword identifiers. */
Status scanner_keyword(ScannerState *state, const char *word, TokenType *out);

/* Consume one identifier or reserved word and append its token. */
Status scanner_identifier(ScannerState *state);

/* Consume one numeric literal and append its token. */
Status scanner_number(ScannerState *state);

/* Consume one character literal and append its raw token. */
Status scanner_character(ScannerState *state);

/* Consume one string literal and append its raw token. */
Status scanner_string(ScannerState *state);

/* Consume applicable whitespace and comments without emitting tokens. */
Status scanner_trivia(ScannerState *state);

/* Consume one operator or separator and append its token. */
Status scanner_operator(ScannerState *state);

#endif

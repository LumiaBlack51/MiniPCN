#ifndef MINIPCN_PARSER_H
#define MINIPCN_PARSER_H

#include "parser/cursor.h"

/* All inputs and state are borrowed unless a transfer is stated.
 * Only STATUS_OK permits reading outputs. Source errors return STATUS_ERROR
 * with a stage diagnostic. Unfinished routines return STATUS_NOT_IMPLEMENTED. */

/* Parse fresh state. Success stores an owned root in state and leaves EOF current. */
Status parser_run(ParserState *state);

/* Consume one program. Success transfers the new subtree to *out. */
Status parse_program(ParserState *state, TreeNode **out);

/* Consume one declaration. Success transfers the new subtree to *out. */
Status parse_declaration(ParserState *state, TreeNode **out);

/* Consume one statement. Success transfers the new subtree to *out. */
Status parse_statement(ParserState *state, TreeNode **out);

/* Consume one expression. Success transfers the new subtree to *out. */
Status parse_expression(ParserState *state, TreeNode **out);

#endif

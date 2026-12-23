#ifndef MINIPCN_RULES_H
#define MINIPCN_RULES_H

#include "parser/cst.h"
#include "parser/lookahead.h"

/* Internal CST rules consume their production, leaving the first following token
 * current. On success *out owns a rule node, including for empty productions. */
typedef Status (*ParseRule)(ParserState *state, CstNode **out);

/* Append the parsed child on success and propagate any failure. */
Status parse_child(ParserState *state, CstNode *parent, ParseRule parse);
/* Transfer a finished node to *out, or discard its partial tree on failure. */
Status finish_rule(CstNode *node, CstNode **out, Status status);
/* Parse an operator/operand sequence into a chain ending in an empty tail. */
Status parse_binary_tail(ParserState *state, CstNode **out, const char *name,
                         bool (*accepts)(TokenType), ParseRule operand,
                         bool (*follows)(TokenType));

/* Declaration, statement and expression rules shared between parser modules. */
Status parse_declaration_cst(ParserState *state, CstNode **out);
Status parse_statement_cst(ParserState *state, CstNode **out);
Status parse_block(ParserState *state, CstNode **out);
Status parse_expression_cst(ParserState *state, CstNode **out);
Status parse_term(ParserState *state, CstNode **out);
Status parse_call(ParserState *state, CstNode **out);
Status parse_arg_list(ParserState *state, CstNode **out);
Status parse_rest_index(ParserState *state, CstNode **out);

/* Practice rules in exercises.c. */
Status parse_call_index(ParserState *state, CstNode **out);
Status parse_index(ParserState *state, CstNode **out);
Status parse_rest_term(ParserState *state, CstNode **out);
Status parse_assign_tail(ParserState *state, CstNode **out);
Status parse_block_body(ParserState *state, CstNode **out);

/* Convert a complete, borrowed program, declaration, statement or expression
 * CST into an owned AST independent of the token list. */
TreeNode *build_ast(const CstNode *syntax);

#endif

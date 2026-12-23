#ifndef MINIPCN_CST_H
#define MINIPCN_CST_H

#include "parser/cursor.h"

/* A grammar-rule node borrows its static name and owns its ordered children.
 * A terminal leaf borrows its token from the parser's input list. */
typedef struct CstNode
{
    const char *rule;
    const Token *token;
    Location at;
    List *children;
} CstNode;

/* Create an owned grammar-rule node. An empty production has no children. */
CstNode *cst_create(const char *rule, Location at);
/* Append an owned subtree to a rule node, transferring ownership. */
void cst_add(CstNode *parent, CstNode *child);
/* Match and consume a terminal, then append its leaf on success. */
Status cst_expect(ParserState *state, CstNode *parent, TokenType type, const char *message);
/* Destroy an owned subtree. The borrowed input tokens remain caller-owned. */
void cst_destroy(void *item);

#endif

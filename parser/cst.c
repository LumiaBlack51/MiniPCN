#include "parser/cst.h"

#include <stdlib.h>

CstNode *cst_create(const char *rule, Location at)
{
    CstNode *node = mem_alloc(1, sizeof(*node));
    node->rule = rule;
    node->at = at;
    node->children = list_create(cst_destroy);
    return node;
}

void cst_add(CstNode *parent, CstNode *child)
{
    list_append(parent->children, child);
}

Status cst_expect(ParserState *state, CstNode *parent, TokenType type, const char *message)
{
    const Token *token = parser_peek(state);
    Status status = parser_expect(state, type, message);
    if (status == STATUS_OK)
    {
        CstNode *leaf = mem_alloc(1, sizeof(*leaf));
        leaf->token = token;
        leaf->at = token->at;
        cst_add(parent, leaf);
    }
    return status;
}

void cst_destroy(void *item)
{
    CstNode *node = item;
    if (node)
    {
        list_destroy(node->children);
        free(node);
    }
}

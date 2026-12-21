#ifndef MINIPCN_TREE_H
#define MINIPCN_TREE_H

#include "common/base.h"
#include "common/list.h"

/* Base type of a declaration or expression, independent of lexical categories. */
typedef enum
{
    TYPE_UNKNOWN,
    TYPE_NUM,
    TYPE_CHAR,
    TYPE_STRING,
    TYPE_VOID
} ValueType;

/* A scalar has rank zero. An array owns rank sizes in source order. */
typedef struct
{
    ValueType base;
    size_t rank;
    size_t *sizes;
} TypeInfo;

/* Copy rank sizes into a new owned type. sizes may be NULL for rank zero. */
TypeInfo *type_create(ValueType base, size_t rank, const size_t *sizes);
/* Release an owned TypeInfo and its dimensions. NULL is safe. */
void type_destroy(void *item);
/* Write the borrowed type to out. NULL means no annotation. */
void type_print(FILE *out, const TypeInfo *type);

/* AST payload categories only. Child nodes retain their insertion order. */
typedef enum
{
    NODE_PROGRAM,
    NODE_VARIABLE,
    NODE_FUNCTION,
    NODE_PARAMETER,
    NODE_BLOCK,
    NODE_IF,
    NODE_ELIF,
    NODE_ELSE,
    NODE_WHILE,
    NODE_DO_WHILE,
    NODE_FOR,
    NODE_BREAK,
    NODE_RETURN,
    NODE_EMPTY,
    NODE_EXPR_STMT,
    NODE_ASSIGN,
    NODE_BINARY,
    NODE_UNARY,
    NODE_CALL,
    NODE_INDEX,
    NODE_NAME,
    NODE_INTEGER,
    NODE_RATIONAL,
    NODE_CHARACTER,
    NODE_STRING
} NodeKind;

/* A node owns text, children and optional type (declared or inferred).
 * The source name and optional semantic links are borrowed. */
typedef struct TreeNode
{
    NodeKind kind;
    Location at;
    char *text;
    List *children;
    TypeInfo *type;
    struct Symbol *symbol;
    struct Scope *scope;
} TreeNode;

/* Return an owned leaf. Copy text (name, operator, raw literal or empty string). */
TreeNode *tree_create(NodeKind kind, const char *text, Location at);
/* Transfer an unattached, disjoint subtree to parent. Return the borrowed child. */
TreeNode *tree_add(TreeNode *parent, TreeNode *child);
/* Return a borrowed zero-based child, or NULL when absent. */
TreeNode *tree_child(const TreeNode *node, size_t index);
/* Release a TreeNode and all its owned data. NULL is safe. */
void tree_destroy(void *item);
/* Return the static display name of a valid node kind. */
const char *node_kind_name(NodeKind kind);
/* Print the borrowed tree, including available types, to out. */
void tree_print(FILE *out, const TreeNode *root);

#endif

#include "common/tree.h"

#include <stdlib.h>
#include <string.h>

TypeInfo *type_create(ValueType base, size_t rank, const size_t *sizes)
{
    TypeInfo *type = mem_alloc(1, sizeof(*type));
    type->base = base;
    type->rank = rank;
    if (rank)
    {
        type->sizes = mem_alloc(rank, sizeof(*sizes));
        memcpy(type->sizes, sizes, rank * sizeof(*sizes));
    }
    return type;
}

void type_destroy(void *item)
{
    TypeInfo *type = item;
    if (type)
    {
        free(type->sizes);
        free(type);
    }
}

void type_print(FILE *out, const TypeInfo *type)
{
    static const char *const names[] = {"?", "num", "char", "string", "void"};
    fputs(type ? names[type->base] : "?", out);
    for (size_t i = 0; type && i < type->rank; i++)
    {
        fprintf(out, "[%zu]", type->sizes[i]);
    }
}

TreeNode *tree_create(NodeKind kind, const char *text, Location at)
{
    TreeNode *node = mem_alloc(1, sizeof(*node));
    node->kind = kind;
    node->at = at;
    node->text = str_copy(text);
    node->children = list_create(tree_destroy);
    return node;
}

TreeNode *tree_add(TreeNode *parent, TreeNode *child)
{
    list_append(parent->children, child);
    return child;
}

TreeNode *tree_child(const TreeNode *node, size_t index)
{
    return list_at(node->children, index);
}

void tree_destroy(void *item)
{
    TreeNode *node = item;
    if (node)
    {
        free(node->text);
        list_destroy(node->children);
        type_destroy(node->type);
        free(node);
    }
}

const char *node_kind_name(NodeKind kind)
{
    static const char *const names[] = {
        [NODE_PROGRAM] = "NODE_PROGRAM",
        [NODE_VARIABLE] = "NODE_VARIABLE",
        [NODE_FUNCTION] = "NODE_FUNCTION",
        [NODE_PARAMETER] = "NODE_PARAMETER",
        [NODE_BLOCK] = "NODE_BLOCK",
        [NODE_IF] = "NODE_IF",
        [NODE_ELIF] = "NODE_ELIF",
        [NODE_ELSE] = "NODE_ELSE",
        [NODE_WHILE] = "NODE_WHILE",
        [NODE_DO_WHILE] = "NODE_DO_WHILE",
        [NODE_FOR] = "NODE_FOR",
        [NODE_BREAK] = "NODE_BREAK",
        [NODE_RETURN] = "NODE_RETURN",
        [NODE_EMPTY] = "NODE_EMPTY",
        [NODE_EXPR_STMT] = "NODE_EXPR_STMT",
        [NODE_ASSIGN] = "NODE_ASSIGN",
        [NODE_BINARY] = "NODE_BINARY",
        [NODE_UNARY] = "NODE_UNARY",
        [NODE_CALL] = "NODE_CALL",
        [NODE_INDEX] = "NODE_INDEX",
        [NODE_NAME] = "NODE_NAME",
        [NODE_INTEGER] = "NODE_INTEGER",
        [NODE_RATIONAL] = "NODE_RATIONAL",
        [NODE_CHARACTER] = "NODE_CHARACTER",
        [NODE_STRING] = "NODE_STRING",
    };
    return names[kind];
}

static void print_node(FILE *out, const TreeNode *node, int depth)
{
    fprintf(out, "%*s%s %s", depth * 2, "", node_kind_name(node->kind), node->text);
    if (node->type)
    {
        fputs(" : ", out);
        type_print(out, node->type);
    }
    fprintf(out, " @ %s:%zu:%zu\n", node->at.file, node->at.line, node->at.column);
    for (const ListNode *it = list_first(node->children); it; it = list_next(it))
    {
        print_node(out, list_item(it), depth + 1);
    }
}

void tree_print(FILE *out, const TreeNode *root)
{
    print_node(out, root, 0);
}

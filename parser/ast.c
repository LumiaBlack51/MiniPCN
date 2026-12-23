#include "parser/rules.h"

#include <assert.h>
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

/* Child positions below follow the productions in docs/grammar.md. */
static const CstNode *child(const CstNode *node, size_t index)
{
    return list_at(node->children, index);
}

static bool is_rule(const CstNode *node, const char *name)
{
    return node->rule && strcmp(node->rule, name) == 0;
}

static TreeNode *expression(const CstNode *node);
static TreeNode *statement(const CstNode *node);

static ValueType base_type(const CstNode *node)
{
    switch (child(node, 0)->token->type)
    {
        case TOK_NUM:
            return TYPE_NUM;
        case TOK_CHAR:
            return TYPE_CHAR;
        case TOK_STRING:
            return TYPE_STRING;
        case TOK_VOID:
            return TYPE_VOID;
        default:
            assert(false);
            return TYPE_UNKNOWN;
    }
}

static TreeNode *variable(const CstNode *declaration, const CstNode *dimension)
{
    const Token *name = child(declaration, 1)->token;
    TreeNode *node = tree_create(NODE_VARIABLE, name->lexeme, name->at);
    size_t rank = 0;
    for (const CstNode *dim = dimension; child(dim, 0); dim = child(dim, 3))
    {
        ++rank;
    }
    size_t *sizes = rank ? mem_alloc(rank, sizeof(*sizes)) : NULL;
    for (size_t i = 0; i < rank; ++i)
    {
        const Token *size = child(dimension, 1)->token;
        errno = 0;
        uintmax_t value = strtoumax(size->lexeme, NULL, 10);
        /* Keep unrepresentable dimensions invalid for semantic checking. */
        sizes[i] = errno == ERANGE || value > SIZE_MAX ? 0 : (size_t)value;
        dimension = child(dimension, 3);
    }
    node->type = type_create(base_type(child(declaration, 0)), rank, sizes);
    free(sizes);
    return node;
}

static TreeNode *block(const CstNode *node)
{
    TreeNode *result = tree_create(NODE_BLOCK, "", node->at);
    const CstNode *body = child(node, 1);
    while (child(body, 0))
    {
        const CstNode *item = child(body, 0);
        if (is_rule(item, "Declaration"))
        {
            tree_add(result, variable(item, child(item, 2)));
        }
        else
        {
            tree_add(result, statement(item));
        }
        body = child(body, 1);
    }
    return result;
}

static TreeNode *top_level(const CstNode *node)
{
    const CstNode *tail = child(node, 2);
    if (is_rule(child(tail, 0), "Dimension"))
    {
        return variable(node, child(tail, 0));
    }

    const Token *name = child(node, 1)->token;
    TreeNode *function = tree_create(NODE_FUNCTION, name->lexeme, name->at);
    function->type = type_create(base_type(child(node, 0)), 0, NULL);
    const CstNode *parameters = child(tail, 1);
    /* ParaList starts with BaseType. Each RestParaList starts with a comma. */
    size_t offset = 0;
    while (child(parameters, offset) && is_rule(child(parameters, offset), "BaseType"))
    {
        const Token *id = child(parameters, offset + 1)->token;
        TreeNode *parameter = tree_create(NODE_PARAMETER, id->lexeme, id->at);
        parameter->type = type_create(base_type(child(parameters, offset)), 0, NULL);
        tree_add(function, parameter);
        parameters = child(parameters, offset + 2);
        offset = 1;
    }
    tree_add(function, block(child(tail, 3)));
    return function;
}

static TreeNode *call(const Token *name, const CstNode *arguments)
{
    TreeNode *result = tree_create(NODE_CALL, name->lexeme, name->at);
    size_t offset = 0;
    while (child(arguments, offset))
    {
        tree_add(result, expression(child(arguments, offset)));
        arguments = child(arguments, offset + 1);
        offset = 1;
    }
    return result;
}

static TreeNode *identifier(const Token *name, const CstNode *suffix)
{
    const CstNode *index = child(suffix, 0);
    if (index->token)
    {
        return call(name, child(suffix, 1));
    }
    TreeNode *result = tree_create(NODE_NAME, name->lexeme, name->at);
    while (child(index, 0))
    {
        TreeNode *access = tree_create(NODE_INDEX, "", index->at);
        tree_add(access, result);
        tree_add(access, expression(child(index, 1)));
        result = access;
        index = child(index, 3);
    }
    return result;
}

static TreeNode *primary(const CstNode *node)
{
    const Token *token = child(node, 0)->token;
    switch (token->type)
    {
        case TOK_ID:
            return identifier(token, child(node, 1));
        case TOK_LPAREN:
            return expression(child(node, 1));
        case TOK_INTEGER:
            return tree_create(NODE_INTEGER, token->lexeme, token->at);
        case TOK_RATIONAL:
            return tree_create(NODE_RATIONAL, token->lexeme, token->at);
        case TOK_CHARACTER:
            return tree_create(NODE_CHARACTER, token->lexeme, token->at);
        case TOK_STRING_LITERAL:
            return tree_create(NODE_STRING, token->lexeme, token->at);
        default:
            assert(false);
            return NULL;
    }
}

static TreeNode *expression(const CstNode *node)
{
    if (is_rule(node, "Primary"))
    {
        return primary(node);
    }
    const CstNode *first = child(node, 0);
    if (is_rule(node, "Factor"))
    {
        if (!first->token)
        {
            return primary(first);
        }
        TreeNode *negation = tree_create(NODE_UNARY, first->token->lexeme, first->at);
        tree_add(negation, expression(child(node, 1)));
        return negation;
    }

    TreeNode *left = expression(first);
    const CstNode *tail = child(node, 1);
    if (is_rule(node, "Expression"))
    {
        if (!child(tail, 0))
        {
            return left;
        }
        const Token *op = child(tail, 0)->token;
        TreeNode *assignment = tree_create(NODE_ASSIGN, op->lexeme, op->at);
        tree_add(assignment, left);
        tree_add(assignment, expression(child(tail, 1)));
        return assignment;
    }

    /* Fold each binary level from the left, including comparisons. */
    while (child(tail, 0))
    {
        const Token *op = child(tail, 0)->token;
        TreeNode *binary = tree_create(NODE_BINARY, op->lexeme, op->at);
        tree_add(binary, left);
        tree_add(binary, expression(child(tail, 1)));
        left = binary;
        tail = child(tail, 2);
    }
    return left;
}

static TreeNode *conditional_block(const CstNode *node, NodeKind kind)
{
    TreeNode *result = tree_create(kind, "", node->at);
    tree_add(result, expression(child(node, 2)));
    tree_add(result, block(child(node, 4)));
    return result;
}

static TreeNode *if_statement(const CstNode *node)
{
    TreeNode *result = conditional_block(node, NODE_IF);
    const CstNode *tail = child(node, 5);
    while (child(tail, 0))
    {
        if (child(tail, 0)->token->type == TOK_ELSE)
        {
            TreeNode *branch = tree_add(result, tree_create(NODE_ELSE, "", tail->at));
            tree_add(branch, block(child(tail, 1)));
            break;
        }
        tree_add(result, conditional_block(tail, NODE_ELIF));
        tail = child(tail, 5);
    }
    return result;
}

static TreeNode *statement(const CstNode *wrapper)
{
    const CstNode *node = child(wrapper, 0);
    if (node->token)
    {
        return tree_create(NODE_EMPTY, "", node->at);
    }
    if (is_rule(node, "Block"))
    {
        return block(node);
    }
    if (is_rule(node, "ExpressionStatement"))
    {
        TreeNode *result = tree_create(NODE_EXPR_STMT, "", node->at);
        tree_add(result, expression(child(node, 0)));
        return result;
    }

    TreeNode *result;
    switch (child(node, 0)->token->type)
    {
        case TOK_IF:
            return if_statement(node);
        case TOK_WHILE:
            return conditional_block(node, NODE_WHILE);
        case TOK_DO:
            result = tree_create(NODE_DO_WHILE, "", node->at);
            tree_add(result, block(child(node, 1)));
            tree_add(result, expression(child(node, 4)));
            return result;
        case TOK_FOR:
            result = tree_create(NODE_FOR, "", node->at);
            tree_add(result, expression(child(node, 2)));
            tree_add(result, expression(child(node, 4)));
            tree_add(result, expression(child(node, 6)));
            tree_add(result, block(child(node, 8)));
            return result;
        case TOK_BREAK:
            return tree_create(NODE_BREAK, "", node->at);
        case TOK_RETURN:
            result = tree_create(NODE_RETURN, "", node->at);
            if (child(child(node, 1), 0))
            {
                tree_add(result, expression(child(child(node, 1), 0)));
            }
            return result;
        default:
            assert(false);
            return NULL;
    }
}

TreeNode *build_ast(const CstNode *syntax)
{
    if (is_rule(syntax, "Program"))
    {
        TreeNode *program = tree_create(NODE_PROGRAM, "", syntax->at);
        const CstNode *items = syntax;
        while (child(items, 0))
        {
            tree_add(program, top_level(child(items, 0)));
            items = child(items, 1);
        }
        return program;
    }
    if (is_rule(syntax, "Declaration"))
    {
        return variable(syntax, child(syntax, 2));
    }
    if (is_rule(syntax, "Statement"))
    {
        return statement(syntax);
    }
    assert(is_rule(syntax, "Expression"));
    return expression(syntax);
}

#include "analyzer/analyzer.h"

#include <string.h>

Status analyzer_run(AnalyzerState *state)
{
    (void)state;
    /* TODO: analyzer_run */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_hash(const char *name, size_t capacity, size_t *out)
{
    if (!name || !out || capacity < 1)
    {
        return STATUS_ERROR;
    }
    const size_t len = strlen(name);
    unsigned long long int total = 0;
    for (size_t i = 0; i < len; ++i)
    {
        total = total * 37 + (unsigned char)name[i];
    }
    *out = total % capacity;
    return STATUS_OK;
}

Status analyzer_open_scope(AnalyzerState *state, const char *label)
{
    Scope *backup = state->current;
    state->current = scope_create(label, state->capacity);
    if (!state->current)
    {
        scope_destroy(state->current);
        return STATUS_ERROR;
    }
    if (backup == NULL)
    {
        state->global = state->current;
    }
    else
    {
        list_append(backup->children, state->current);
    }
    state->current->parent = backup;
    return STATUS_OK;
}

Status analyzer_close_scope(AnalyzerState *state)
{
    if (state && state->current)
    {
        state->current = state->current->parent;
        return STATUS_OK;
    }
    return STATUS_ERROR;
}

Status analyzer_insert(AnalyzerState *state, Symbol *symbol)
{
    if (!state || !symbol || !(state->current))
        return STATUS_ERROR;
    size_t hash;
    Status status = analyzer_hash(symbol->name, state->current->capacity, &hash);
    if (status != STATUS_OK)
        return STATUS_ERROR;
    if (!(state->current->slots))
        return STATUS_ERROR;
    Symbol *temp = NULL;
    analyzer_lookup_local(state->current, symbol->name, &temp);
    if (temp)
        return STATUS_ERROR;
    List *bucket = scope_ensure_bucket(state->current, hash);
    list_append(bucket, symbol);
    symbol->owner = state->current;
    list_append(state->current->symbols, symbol);
    return STATUS_OK;
}

Status analyzer_lookup_local(const Scope *scope, const char *name, Symbol **out)
{
    if (!scope || !name || !out)
        return STATUS_ERROR;
    size_t hash;
    Status status = analyzer_hash(name, scope->capacity, &hash);
    if (status != STATUS_OK)
    {
        return status;
    }
    if (!(scope->slots))
    {
        goto notfound;
    }
    if (!(scope->slots[hash]))
        goto notfound;
    const ListNode *pos = list_first(scope->slots[hash]);

    bool found = false;
    Symbol *symbol = list_item(pos);
    while (pos)
    {
        if (strcmp(symbol->name, name) == 0)
        {
            found = true;
            break;
        }
        pos = list_next(pos);
        symbol = list_item(pos);
    }
    if (found)
    {
        *out = symbol;
    }
    else
    {
    notfound:
        *out = NULL;
    }

    return STATUS_OK;
}

Status analyzer_lookup(AnalyzerState *state, const char *name, Symbol **out)
{
    if (!state || !state->current || !name || !out)
    {
        return STATUS_ERROR;
    }

    for (const Scope *scope = state->current; scope; scope = scope->parent)
    {
        Status status = analyzer_lookup_local(scope, name, out);
        if (status != STATUS_OK || *out)
        {
            return status;
        }
    }

    *out = NULL;
    return STATUS_OK;
}
static Status analyze_node(AnalyzerState *state, TreeNode *node);

Status analyzer_build_symbols(AnalyzerState *state)
{
    if (!state)
        return STATUS_ERROR;
    analyzer_open_scope(state, "Global");

    const ListNode *statement = list_first(state->root->children);
    while (statement)
    {
        TreeNode *tree_node = list_item(statement);
        NodeKind kind = tree_node->kind;
        Symbol *symbol;
        analyze_node(state, tree_node);
        statement = list_next(statement);
    }
    return STATUS_OK;
}

static Status analyze_node(AnalyzerState *state, TreeNode *node)
{
    if (node->kind == NODE_FUNCTION)
    {
        Symbol *same;
        Status status = analyzer_lookup(state, node->text, &same);
        if (status != STATUS_OK)
        {
            return STATUS_ERROR;
        }
        if (same)
        {
            return STATUS_ERROR;
        }
        Symbol *symbol = symbol_create(node->text, SYMBOL_FUNCTION, node->type, node->at);
        analyzer_insert(state, symbol);

        analyzer_open_scope(state, node->text);
        const ListNode *statement = list_first(node->children);
        while (statement)
        {
            TreeNode *tree_node = list_item(statement);
            NodeKind kind = tree_node->kind;
            Symbol *symbol;
            if (kind == NODE_PARAMETER)
            {
                symbol = symbol_create(tree_node->text, SYMBOL_PARAMETER, tree_node->type,
                                       tree_node->at);
                analyzer_insert(state, symbol);
            }
            else if (kind == NODE_BLOCK)
            {
                const ListNode *substatement = list_first(tree_node->children);
                while (substatement)
                {
                    analyze_node(state, list_item(substatement));
                    substatement = list_next(substatement);
                }
            }
            else
            {
                return STATUS_ERROR;
            }
            statement = list_next(statement);
        }
        analyzer_close_scope(state);
    }
    else
    {
        if (node->kind == NODE_BLOCK)
        {
            analyzer_open_scope(state, "block");
        }
        else if (node->kind == NODE_NAME || node->kind == NODE_CALL)
        {
            Status status = analyzer_resolve(state, node);
            if (status != STATUS_OK)
            {
                return status;
            }
        }
        else if (node->kind == NODE_VARIABLE)
        {
            Symbol *same;
            Status status = analyzer_lookup_local(state->current, node->text, &same);
            if (status != STATUS_OK)
            {
                return STATUS_ERROR;
            }
            if (same)
            {
                return STATUS_ERROR;
            }
            Symbol *symbol;
            if (node->type->rank == 0)
            {
                symbol = symbol_create(node->text, SYMBOL_VARIABLE, node->type, node->at);
            }
            else
            {
                symbol = symbol_create(node->text, SYMBOL_ARRAY, node->type, node->at);
            }
            analyzer_insert(state, symbol);
        }
        // process children
        List *children = node->children;
        const ListNode *pos = list_first(children);
        while (pos)
        {
            analyze_node(state, list_item(pos));
            pos = list_next(pos);
        }
        if (node->kind == NODE_BLOCK)
        {
            analyzer_close_scope(state);
        }
    }
    return STATUS_OK;
}

Status analyzer_resolve(AnalyzerState *state, TreeNode *use)
{
    if (!state || !use)
    {
        return STATUS_ERROR;
    }
    Symbol *same;
    Status status = analyzer_lookup(state, use->text, &same);
    if (status != STATUS_OK)
    {
        return STATUS_ERROR;
    }
    if (same)
    {
        use->symbol = same;
        symbol_add_reference(same, use->at);
        return STATUS_OK;
    }

    return STATUS_ERROR;
}

Status analyzer_check_types(AnalyzerState *state)
{
    (void)state;
    /* TODO: analyzer_check_types */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_check_function(AnalyzerState *state, TreeNode *node)
{
    (void)state;
    (void)node;
    /* TODO: analyzer_check_function */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_check_array(AnalyzerState *state, TreeNode *node)
{
    (void)state;
    (void)node;
    /* TODO: analyzer_check_array */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_check_break(AnalyzerState *state, TreeNode *node)
{
    (void)state;
    (void)node;
    /* TODO: analyzer_check_break */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_check_return(AnalyzerState *state, TreeNode *node)
{
    (void)state;
    (void)node;
    /* TODO: analyzer_check_return */
    return STATUS_NOT_IMPLEMENTED;
}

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
    if (!state || !label || !state->capacity || (!state->current && state->global))
    {
        return STATUS_ERROR;
    }

    Scope *parent = state->current;
    Scope *scope = scope_create(label, state->capacity);
    scope->parent = parent;
    if (parent)
    {
        list_append(parent->children, scope);
    }
    else
    {
        state->global = scope;
    }
    state->current = scope;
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
    Symbol *existing;
    status = analyzer_lookup_local(state->current, symbol->name, &existing);
    if (status != STATUS_OK)
    {
        return status;
    }
    if (existing)
    {
        return analyzer_error(state, symbol->declared, "duplicate declaration");
    }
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

static Status analyze_children(AnalyzerState *state, TreeNode *node)
{
    for (const ListNode *it = list_first(node->children); it; it = list_next(it))
    {
        Status status = analyze_node(state, list_item(it));
        if (status != STATUS_OK)
        {
            return status;
        }
    }
    return STATUS_OK;
}

Status analyzer_build_symbols(AnalyzerState *state)
{
    if (!state || !state->root || state->root->kind != NODE_PROGRAM || state->global ||
        state->current)
    {
        return STATUS_ERROR;
    }
    Status status = analyzer_open_scope(state, "Global");
    if (status != STATUS_OK)
    {
        return status;
    }
    return analyze_children(state, state->root);
}

static Status declare_symbol(AnalyzerState *state, const TreeNode *node, SymbolKind kind)
{
    const TypeInfo *type = node->type;
    TypeInfo *copy = type ? type_create(type->base, type->rank, type->sizes) : NULL;
    Symbol *symbol = symbol_create(node->text, kind, copy, node->at);
    Status status = analyzer_insert(state, symbol);
    if (status != STATUS_OK)
    {
        symbol_destroy(symbol);
    }
    return status;
}

static Status analyze_node(AnalyzerState *state, TreeNode *node)
{
    if (node->kind == NODE_FUNCTION)
    {
        Status status = declare_symbol(state, node, SYMBOL_FUNCTION);
        if (status != STATUS_OK)
        {
            return status;
        }
        status = analyzer_open_scope(state, node->text);
        if (status != STATUS_OK)
        {
            return status;
        }

        for (const ListNode *it = list_first(node->children); it; it = list_next(it))
        {
            TreeNode *child = list_item(it);
            if (child->kind == NODE_PARAMETER)
            {
                status = declare_symbol(state, child, SYMBOL_PARAMETER);
            }
            else if (child->kind == NODE_BLOCK)
            {
                status = analyze_children(state, child);
            }
            else
            {
                status = STATUS_ERROR;
            }
            if (status != STATUS_OK)
            {
                break;
            }
        }
        Status close_status = analyzer_close_scope(state);
        return status == STATUS_OK ? close_status : status;
    }

    if (node->kind == NODE_VARIABLE)
    {
        if (!node->type)
        {
            return STATUS_ERROR;
        }
        SymbolKind kind = node->type->rank ? SYMBOL_ARRAY : SYMBOL_VARIABLE;
        return declare_symbol(state, node, kind);
    }

    if (node->kind == NODE_BLOCK)
    {
        Status status = analyzer_open_scope(state, "block");
        if (status != STATUS_OK)
        {
            return status;
        }
        status = analyze_children(state, node);
        Status close_status = analyzer_close_scope(state);
        return status == STATUS_OK ? close_status : status;
    }

    if (node->kind == NODE_NAME || node->kind == NODE_CALL)
    {
        Status status = analyzer_resolve(state, node);
        if (status != STATUS_OK)
        {
            return status;
        }
    }
    return analyze_children(state, node);
}

Status analyzer_resolve(AnalyzerState *state, TreeNode *use)
{
    if (!state || !use)
    {
        return STATUS_ERROR;
    }
    Symbol *symbol;
    Status status = analyzer_lookup(state, use->text, &symbol);
    if (status != STATUS_OK)
    {
        return status;
    }
    if (!symbol)
    {
        return analyzer_error(state, use->at, "undeclared identifier");
    }

    use->symbol = symbol;
    symbol_add_reference(symbol, use->at);
    return STATUS_OK;
}

static Status check_node_type(AnalyzerState *state, TreeNode *node)
{
    if (node->kind == NODE_ASSIGN)
    {
        List *children = node->children;
        const ListNode *firstnode = list_first(children);
        TreeNode *first = list_item(firstnode);
        NodeKind type = first->kind;
        if (type != NODE_NAME && (type != NODE_INDEX || first->type->rank == 0))
        {
            return STATUS_ERROR;
        }
        const ListNode *restnode = list_next(firstnode);
        TreeNode *second = list_item(restnode);
        check_node_type(state, first);
        check_node_type(state, second);
        if (first->type != second ->type)
        {
            return STATUS_ERROR;
        }
        node->type = first->type;
    }
    else if (node->kind == NODE_BINARY)
    {
    }
    else if (node->kind == NODE_UNARY)
    {
    }
    else if (node->kind == NODE_NAME)
    {
    }
    else if (node->kind == NODE_INDEX)
    {
    }
    else if (node->kind == NODE_CHARACTER)
    {
    }
    else if (node->kind == NODE_INTEGER)
    {
    }
    else if (node->kind == NODE_CHARACTER)
    {
    }
    else if (node->kind == NODE_STRING)
    {
    }
    else if (node->kind == NODE_CALL)
    {
    }
}

Status analyzer_check_types(AnalyzerState *state)
{
    List *children = state->root->children;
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

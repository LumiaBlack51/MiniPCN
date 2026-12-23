#include "analyzer/analyzer.h"

#include <string.h>
#include <math.h>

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
    }else
    {
        list_append(backup->children, state->current);
    }
    state->current->parent = backup;
    return STATUS_OK;
}

Status analyzer_close_scope(AnalyzerState *state)
{
    (void)state;
    /* TODO: analyzer_close_scope */
    return STATUS_NOT_IMPLEMENTED;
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
    (void)state;
    (void)name;
    (void)out;
    /* TODO: analyzer_lookup */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_build_symbols(AnalyzerState *state)
{
    (void)state;
    /* TODO: analyzer_build_symbols */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_resolve(AnalyzerState *state, TreeNode *use)
{
    (void)state;
    (void)use;
    /* TODO: analyzer_resolve */
    return STATUS_NOT_IMPLEMENTED;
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

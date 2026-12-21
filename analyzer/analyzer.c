#include "analyzer/analyzer.h"

Status analyzer_run(AnalyzerState *state)
{
    (void)state;
    /* TODO: analyzer_run */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_hash(const char *name, size_t capacity, size_t *out)
{
    (void)name;
    (void)capacity;
    (void)out;
    /* TODO: analyzer_hash */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_open_scope(AnalyzerState *state, const char *label)
{
    (void)state;
    (void)label;
    /* TODO: analyzer_open_scope */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_close_scope(AnalyzerState *state)
{
    (void)state;
    /* TODO: analyzer_close_scope */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_insert(AnalyzerState *state, Symbol *symbol)
{
    (void)state;
    (void)symbol;
    /* TODO: analyzer_insert */
    return STATUS_NOT_IMPLEMENTED;
}

Status analyzer_lookup_local(const Scope *scope, const char *name, Symbol **out)
{
    (void)scope;
    (void)name;
    (void)out;
    /* TODO: analyzer_lookup_local */
    return STATUS_NOT_IMPLEMENTED;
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

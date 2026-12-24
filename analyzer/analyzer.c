#include "analyzer/analyzer.h"

#include <string.h>

Status analyzer_run(AnalyzerState *state)
{
    Status status = analyzer_build_symbols(state);
    return status == STATUS_OK ? analyzer_check_types(state) : status;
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

static TypeInfo *copy_type(const TypeInfo *type)
{
    return type ? type_create(type->base, type->rank, type->sizes) : NULL;
}

static Status declare_symbol(AnalyzerState *state, const TreeNode *node, SymbolKind kind)
{
    Symbol *symbol = symbol_create(node->text, kind, copy_type(node->type), node->at);
    if (kind == SYMBOL_FUNCTION)
    {
        for (const ListNode *it = list_first(node->children); it; it = list_next(it))
        {
            const TreeNode *parameter = list_item(it);
            if (parameter->kind != NODE_PARAMETER)
            {
                break;
            }
            if (!parameter->type)
            {
                symbol_destroy(symbol);
                return analyzer_error(state, parameter->at, "missing parameter type");
            }
            list_append(symbol->parameters, copy_type(parameter->type));
        }
    }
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

static bool is_scalar(const TypeInfo *type)
{
    return type && type->rank == 0 &&
           (type->base == TYPE_NUM || type->base == TYPE_CHAR || type->base == TYPE_STRING);
}

static bool is_num(const TypeInfo *type)
{
    return type && type->rank == 0 && type->base == TYPE_NUM;
}

static bool same_scalar_type(const TypeInfo *left, const TypeInfo *right)
{
    return is_scalar(left) && is_scalar(right) && left->base == right->base;
}

static Status annotate_type(TreeNode *node, ValueType base, size_t rank, const size_t *sizes)
{
    TypeInfo *type = type_create(base, rank, sizes);
    type_destroy(node->type);
    node->type = type;
    return STATUS_OK;
}

static Status check_assignment(AnalyzerState *state, TreeNode *node)
{
    const TreeNode *left = tree_child(node, 0);
    const TreeNode *right = tree_child(node, 1);
    bool assignable = left->kind == NODE_INDEX ||
                      (left->kind == NODE_NAME && left->symbol &&
                       (left->symbol->kind == SYMBOL_VARIABLE ||
                        left->symbol->kind == SYMBOL_PARAMETER));
    if (!assignable || !is_scalar(left->type))
    {
        return analyzer_error(state, node->at, "assignment target must be a scalar variable or array element");
    }
    if (!same_scalar_type(left->type, right->type))
    {
        return analyzer_error(state, node->at, "incompatible assignment types");
    }
    return annotate_type(node, left->type->base, 0, NULL);
}

static Status check_binary(AnalyzerState *state, TreeNode *node)
{
    const TypeInfo *left = tree_child(node, 0)->type;
    const TypeInfo *right = tree_child(node, 1)->type;
    if (strcmp(node->text, "==") == 0 || strcmp(node->text, "!=") == 0)
    {
        if (!same_scalar_type(left, right))
        {
            return analyzer_error(state, node->at, "equality requires scalars of the same type");
        }
    }
    else if (!is_num(left) || !is_num(right))
    {
        return analyzer_error(state, node->at, "binary operator requires two num scalars");
    }
    return annotate_type(node, TYPE_NUM, 0, NULL);
}

static Status check_condition(AnalyzerState *state, const TreeNode *condition)
{
    if (!is_num(condition->type))
    {
        return analyzer_error(state, condition->at, "condition must have type num");
    }
    return STATUS_OK;
}

static Status check_discarded_expression(AnalyzerState *state, const TreeNode *expr)
{
    if (is_scalar(expr->type) ||
        (expr->kind == NODE_CALL && expr->type && expr->type->base == TYPE_VOID))
    {
        return STATUS_OK;
    }
    return analyzer_error(state, expr->at, "expected a scalar expression or void call");
}

static Status check_typed_node(AnalyzerState *state, TreeNode *node)
{
    switch (node->kind)
    {
        case NODE_INTEGER:
            return annotate_type(node, TYPE_NUM, 0, NULL);
        case NODE_RATIONAL:
        {
            const char *separator = strchr(node->text, '|');
            if (!separator || separator[1 + strspn(separator + 1, "0")] == '\0')
            {
                return analyzer_error(state, node->at, "rational denominator must be nonzero");
            }
            return annotate_type(node, TYPE_NUM, 0, NULL);
        }
        case NODE_CHARACTER:
            return annotate_type(node, TYPE_CHAR, 0, NULL);
        case NODE_STRING:
            return annotate_type(node, TYPE_STRING, 0, NULL);
        case NODE_NAME:
        {
            const Symbol *symbol = node->symbol;
            if (!symbol || !symbol->type || symbol->kind == SYMBOL_FUNCTION)
            {
                return analyzer_error(state, node->at, "expected a variable or parameter name");
            }
            return annotate_type(node, symbol->type->base, symbol->type->rank, symbol->type->sizes);
        }
        case NODE_ASSIGN:
            return check_assignment(state, node);
        case NODE_BINARY:
            return check_binary(state, node);
        case NODE_UNARY:
            if (!is_num(tree_child(node, 0)->type))
            {
                return analyzer_error(state, node->at, "unary negation requires a num scalar");
            }
            return annotate_type(node, TYPE_NUM, 0, NULL);
        case NODE_CALL:
        case NODE_FUNCTION:
            return analyzer_check_function(state, node);
        case NODE_INDEX:
            return analyzer_check_array(state, node);
        case NODE_VARIABLE:
            if (node->type && node->type->rank)
            {
                return analyzer_check_array(state, node);
            }
            if (!is_scalar(node->type))
            {
                return analyzer_error(state, node->at, "invalid variable type");
            }
            return STATUS_OK;
        case NODE_PARAMETER:
            if (!is_scalar(node->type))
            {
                return analyzer_error(state, node->at, "parameter must have a scalar type");
            }
            return STATUS_OK;
        case NODE_IF:
        case NODE_ELIF:
        case NODE_WHILE:
            return check_condition(state, tree_child(node, 0));
        case NODE_DO_WHILE:
            return check_condition(state, tree_child(node, 1));
        case NODE_FOR:
        {
            Status status = check_discarded_expression(state, tree_child(node, 0));
            if (status == STATUS_OK)
            {
                status = check_condition(state, tree_child(node, 1));
            }
            if (status == STATUS_OK)
            {
                status = check_discarded_expression(state, tree_child(node, 2));
            }
            return status;
        }
        case NODE_BREAK:
            return analyzer_check_break(state, node);
        case NODE_RETURN:
            return analyzer_check_return(state, node);
        case NODE_EXPR_STMT:
            return check_discarded_expression(state, tree_child(node, 0));
        case NODE_PROGRAM:
        {
            Symbol *main_symbol;
            Status status = analyzer_lookup_local(state->global, "main", &main_symbol);
            if (status != STATUS_OK)
            {
                return status;
            }
            if (!main_symbol || main_symbol->kind != SYMBOL_FUNCTION)
            {
                Location at = main_symbol ? main_symbol->declared : node->at;
                return analyzer_error(state, at, "program requires a void main() function");
            }
            return STATUS_OK;
        }
        case NODE_BLOCK:
        case NODE_ELSE:
        case NODE_EMPTY:
            return STATUS_OK;
    }
    return STATUS_ERROR;
}

static Status check_node_type(AnalyzerState *state, TreeNode *node)
{
    const TreeNode *saved_function = state->function;
    size_t saved_loop_depth = state->loop_depth;
    if (node->kind == NODE_FUNCTION)
    {
        state->function = node;
        state->loop_depth = 0;
    }
    else if (node->kind == NODE_WHILE || node->kind == NODE_DO_WHILE || node->kind == NODE_FOR)
    {
        ++state->loop_depth;
    }

    Status status = STATUS_OK;
    for (const ListNode *it = list_first(node->children); it; it = list_next(it))
    {
        status = check_node_type(state, list_item(it));
        if (status != STATUS_OK)
        {
            break;
        }
    }
    if (status == STATUS_OK)
    {
        status = check_typed_node(state, node);
    }
    state->function = saved_function;
    state->loop_depth = saved_loop_depth;
    return status;
}

Status analyzer_check_types(AnalyzerState *state)
{
    if (!state || !state->root || !state->global)
    {
        return STATUS_ERROR;
    }
    return check_node_type(state, state->root);
}

Status analyzer_check_function(AnalyzerState *state, TreeNode *node)
{
    if (node->kind == NODE_FUNCTION)
    {
        if (!is_scalar(node->type) &&
            (!node->type || node->type->base != TYPE_VOID || node->type->rank != 0))
        {
            return analyzer_error(state, node->at, "invalid function return type");
        }
        const TreeNode *first = tree_child(node, 0);
        if (strcmp(node->text, "main") == 0 &&
            (node->type->base != TYPE_VOID || (first && first->kind == NODE_PARAMETER)))
        {
            return analyzer_error(state, node->at, "main must have return type void and no parameters");
        }
        return STATUS_OK;
    }

    const Symbol *function = node->symbol;
    if (!function || function->kind != SYMBOL_FUNCTION || !function->type)
    {
        return analyzer_error(state, node->at, "call target must be a function");
    }
    if (list_size(node->children) != list_size(function->parameters))
    {
        return analyzer_error(state, node->at, "wrong number of function arguments");
    }

    const ListNode *parameter = list_first(function->parameters);
    for (const ListNode *it = list_first(node->children); it; it = list_next(it))
    {
        const TreeNode *argument = list_item(it);
        if (!same_scalar_type(argument->type, list_item(parameter)))
        {
            return analyzer_error(state, argument->at, "argument type does not match parameter type");
        }
        parameter = list_next(parameter);
    }
    return annotate_type(node, function->type->base, function->type->rank, function->type->sizes);
}

Status analyzer_check_array(AnalyzerState *state, TreeNode *node)
{
    if (node->kind == NODE_VARIABLE)
    {
        const TypeInfo *type = node->type;
        if (type->base == TYPE_VOID || type->base == TYPE_UNKNOWN)
        {
            return analyzer_error(state, node->at, "invalid array element type");
        }
        for (size_t i = 0; i < type->rank; ++i)
        {
            if (type->sizes[i] == 0)
            {
                return analyzer_error(state, node->at, "array dimensions must be positive");
            }
        }
        return STATUS_OK;
    }

    const TypeInfo *array = tree_child(node, 0)->type;
    const TreeNode *index = tree_child(node, 1);
    if (!array || array->rank == 0)
    {
        return analyzer_error(state, node->at, "indexing requires an array");
    }
    if (!is_num(index->type))
    {
        return analyzer_error(state, index->at, "array index must have type num");
    }
    return annotate_type(node, array->base, array->rank - 1, array->sizes + 1);
}

Status analyzer_check_break(AnalyzerState *state, TreeNode *node)
{
    if (state->loop_depth == 0)
    {
        return analyzer_error(state, node->at, "break must be inside a loop");
    }
    return STATUS_OK;
}

Status analyzer_check_return(AnalyzerState *state, TreeNode *node)
{
    if (!state->function || !state->function->type)
    {
        return analyzer_error(state, node->at, "return must be inside a typed function");
    }
    const TypeInfo *expected = state->function->type;
    const TreeNode *value = tree_child(node, 0);
    if (expected->base == TYPE_VOID)
    {
        if (value)
        {
            return analyzer_error(state, node->at, "void function cannot return a value");
        }
    }
    else if (!value || !same_scalar_type(expected, value->type))
    {
        return analyzer_error(state, node->at, "return value must match the function return type");
    }
    return STATUS_OK;
}

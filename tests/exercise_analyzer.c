#include "fixtures.h"

typedef struct
{
    const char *name;
    int (*check)(const char *name, DiagnosticKind error);
    DiagnosticKind error;
} AnalysisCase;

static TreeNode *add_main(TreeNode *root)
{
    TreeNode *fn = tree_add(root, make_typed(NODE_FUNCTION, "main", 5, TYPE_VOID));
    return tree_add(fn, make_node(NODE_BLOCK, "", 5));
}

static TreeNode *statement(TreeNode *block, TreeNode *expr)
{
    TreeNode *stmt = tree_add(block, make_node(NODE_EXPR_STMT, "", expr->at.line));
    return tree_add(stmt, expr);
}

static int analyze(TreeNode *root, DiagnosticKind error)
{
    AnalyzerState state;
    analyzer_init(&state, root, 7);
    Status status = analyzer_run(&state);
    int result = check_result(status, &state.diag, error);
    if (status == STATUS_OK)
    {
        CHECK(state.global && !state.global->parent);
    }
    analyzer_destroy(&state);
    tree_destroy(root);
    return result;
}

static int nested_names(const char *name, DiagnosticKind error)
{
    (void)name;
    TreeNode *root = make_node(NODE_PROGRAM, "", 1);
    tree_add(root, make_typed(NODE_VARIABLE, "x", 1, TYPE_NUM));
    TreeNode *body = add_main(root);
    TreeNode *block = tree_add(body, make_node(NODE_BLOCK, "", 6));
    TreeNode *before = statement(block, make_node(NODE_NAME, "x", 7));
    tree_add(block, make_typed(NODE_VARIABLE, "x", 8, TYPE_CHAR));
    TreeNode *inside = statement(block, make_node(NODE_NAME, "x", 9));
    TreeNode *after = statement(body, make_node(NODE_NAME, "x", 10));

    AnalyzerState state;
    analyzer_init(&state, root, 7);
    Status status = analyzer_run(&state);
    int result = check_result(status, &state.diag, error);
    if (status == STATUS_OK)
    {
        CHECK(state.global && before->symbol && inside->symbol);
        CHECK(before->symbol == after->symbol && before->symbol != inside->symbol);
        CHECK(before->symbol->declared.line == 1 && inside->symbol->declared.line == 8);
        CHECK(before->symbol->owner == state.global);
        Scope *inner = inside->symbol->owner;
        CHECK(inner && inner->parent && inner->parent->parent == state.global);
        CHECK(list_size(before->symbol->references) == 2);
        CHECK(list_size(inside->symbol->references) == 1);
        const Location *use = list_at(inside->symbol->references, 0);
        CHECK(use->line == 9);
        CHECK(before->type && before->type->base == TYPE_NUM);
        CHECK(inside->type && inside->type->base == TYPE_CHAR);
        CHECK(after->type && after->type->base == TYPE_NUM);
    }
    analyzer_destroy(&state);
    tree_destroy(root);
    return result;
}

static int collision(const char *name, DiagnosticKind error)
{
    (void)name;
    AnalyzerState state;
    analyzer_init(&state, NULL, 1);
    state.global = scope_create("fixture", 1);
    state.current = state.global;
    Symbol *a = symbol_create("a", SYMBOL_VARIABLE, type_create(TYPE_NUM, 0, NULL),
                              (Location){"fixture", 1, 1});
    Symbol *b = symbol_create("b", SYMBOL_VARIABLE, type_create(TYPE_CHAR, 0, NULL),
                              (Location){"fixture", 2, 1});
    Status status = analyzer_insert(&state, a);
    if (status != STATUS_OK)
    {
        symbol_destroy(a);
        symbol_destroy(b);
    }
    else
    {
        status = analyzer_insert(&state, b);
        if (status != STATUS_OK)
        {
            symbol_destroy(b);
        }
    }
    Symbol *found = NULL;
    if (status == STATUS_OK)
    {
        status = analyzer_lookup_local(state.global, "a", &found);
        if (status == STATUS_OK)
        {
            CHECK(found == a && found->owner == state.global);
            status = analyzer_lookup_local(state.global, "b", &found);
            if (status == STATUS_OK)
            {
                CHECK(found == b && found->owner == state.global);
            }
        }
    }
    int result = check_result(status, &state.diag, error);
    analyzer_destroy(&state);
    return result;
}

static int function_case(const char *name, DiagnosticKind error)
{
    TreeNode *root = make_node(NODE_PROGRAM, "", 1);
    bool forward = strcmp(name, "forward_call") == 0;
    TreeNode *body = forward ? add_main(root) : NULL;
    TreeNode *fn = tree_add(root, make_typed(NODE_FUNCTION, "f", forward ? 8 : 1, TYPE_NUM));
    tree_add(fn, make_typed(NODE_PARAMETER, "x", forward ? 8 : 1, TYPE_NUM));
    TreeNode *block = tree_add(fn, make_node(NODE_BLOCK, "", forward ? 8 : 1));
    if (strcmp(name, "duplicate_parameter") == 0)
    {
        tree_add(block, make_typed(NODE_VARIABLE, "x", 2, TYPE_NUM));
    }
    TreeNode *ret = tree_add(block, make_node(NODE_RETURN, "", forward ? 9 : 3));
    if (strcmp(name, "wrong_return") == 0)
    {
        tree_add(ret, make_node(NODE_CHARACTER, "'x'", 3));
    }
    else if (strcmp(name, "empty_return") != 0)
    {
        tree_add(ret, make_node(NODE_NAME, "x", forward ? 9 : 3));
    }
    if (!forward)
    {
        body = add_main(root);
    }
    if (strcmp(name, "shadow_function") == 0)
    {
        tree_add(body, make_typed(NODE_VARIABLE, "f", 6, TYPE_NUM));
    }
    TreeNode *call = statement(body, make_node(NODE_CALL, "f", 7));
    if (strcmp(name, "argument_type") == 0)
    {
        tree_add(call, make_node(NODE_STRING, "\"x\"", 7));
    }
    else if (strcmp(name, "argument_count") != 0)
    {
        tree_add(call, make_node(NODE_INTEGER, "1", 7));
    }

    AnalyzerState state;
    analyzer_init(&state, root, 7);
    Status status = analyzer_run(&state);
    int result = check_result(status, &state.diag, error);
    if (status == STATUS_OK)
    {
        CHECK(call->type && call->type->base == TYPE_NUM && call->type->rank == 0);
        CHECK(call->symbol && call->symbol->kind == SYMBOL_FUNCTION);
        CHECK(list_size(call->symbol->parameters) == 1);
        const TypeInfo *parameter = list_at(call->symbol->parameters, 0);
        CHECK(parameter->base == TYPE_NUM && parameter->rank == 0);
    }
    analyzer_destroy(&state);
    tree_destroy(root);
    return result;
}

static int array_case(const char *name, DiagnosticKind error)
{
    TreeNode *root = make_node(NODE_PROGRAM, "", 1);
    TreeNode *grid = tree_add(root, make_node(NODE_VARIABLE, "grid", 1));
    size_t sizes[] = {2, strcmp(name, "zero_size") == 0 ? 0 : 3};
    grid->type = type_create(TYPE_STRING, 2, sizes);
    TreeNode *body = add_main(root);
    TreeNode *first = make_node(NODE_INDEX, "", 6);
    tree_add(first, make_node(NODE_NAME, "grid", 6));
    if (strcmp(name, "index_type") == 0)
    {
        tree_add(first, make_node(NODE_CHARACTER, "'a'", 6));
    }
    else
    {
        tree_add(first, make_node(NODE_INTEGER, "0", 6));
    }
    TreeNode *value = first;
    if (strcmp(name, "partial_array") != 0)
    {
        value = make_node(NODE_INDEX, "", 6);
        tree_add(value, first);
        tree_add(value, make_node(NODE_INTEGER, "1", 6));
    }
    statement(body, value);
    AnalyzerState state;
    analyzer_init(&state, root, 7);
    Status status = analyzer_run(&state);
    int result = check_result(status, &state.diag, error);
    if (status == STATUS_OK)
    {
        CHECK(first->type && first->type->rank == 1 && first->type->sizes[0] == 3);
        CHECK(value->type && value->type->rank == 0 && value->type->base == TYPE_STRING);
        CHECK(grid->type->rank == 2 && grid->type->sizes[0] == 2);
    }
    analyzer_destroy(&state);
    tree_destroy(root);
    return result;
}

static int program_case(const char *name, DiagnosticKind error)
{
    TreeNode *root = make_node(NODE_PROGRAM, "", 1);
    if (strcmp(name, "missing_main") == 0)
    {
        tree_add(root, make_typed(NODE_VARIABLE, "x", 1, TYPE_NUM));
        return analyze(root, error);
    }
    TreeNode *body = add_main(root);
    if (strcmp(name, "main_type") == 0)
    {
        tree_child(root, 0)->type->base = TYPE_NUM;
    }
    else if (strcmp(name, "early_reference") == 0)
    {
        statement(body, make_node(NODE_NAME, "x", 6));
        tree_add(body, make_typed(NODE_VARIABLE, "x", 7, TYPE_NUM));
    }
    else if (strcmp(name, "duplicate") == 0)
    {
        tree_add(body, make_typed(NODE_VARIABLE, "x", 6, TYPE_NUM));
        tree_add(body, make_typed(NODE_VARIABLE, "x", 7, TYPE_CHAR));
    }
    else if (strcmp(name, "zero_denominator") == 0)
    {
        statement(body, make_node(NODE_RATIONAL, "7|00", 6));
    }
    else if (strcmp(name, "void_return_value") == 0)
    {
        TreeNode *ret = tree_add(body, make_node(NODE_RETURN, "", 6));
        tree_add(ret, make_node(NODE_INTEGER, "1", 6));
    }
    else if (strcmp(name, "invalid_assignment") == 0)
    {
        TreeNode *assign = statement(body, make_node(NODE_ASSIGN, "=", 6));
        tree_add(assign, make_node(NODE_INTEGER, "1", 6));
        tree_add(assign, make_node(NODE_INTEGER, "2", 6));
    }
    else if (strcmp(name, "break_outside") == 0)
    {
        tree_add(body, make_node(NODE_BREAK, "", 6));
    }
    else
    {
        CHECK(!strcmp(name, "nested_break") || !strcmp(name, "condition_type"));
        TreeNode *loop = tree_add(body, make_node(NODE_WHILE, "", 6));
        if (strcmp(name, "condition_type") == 0)
        {
            tree_add(loop, make_node(NODE_STRING, "\"x\"", 6));
        }
        else
        {
            tree_add(loop, make_node(NODE_INTEGER, "1", 6));
        }
        TreeNode *outer = tree_add(loop, make_node(NODE_BLOCK, "", 6));
        TreeNode *inner = tree_add(outer, make_node(NODE_BLOCK, "", 7));
        tree_add(inner, make_node(NODE_BREAK, "", 8));
        tree_add(body, make_node(NODE_RETURN, "", 9));
    }
    return analyze(root, error);
}

static const AnalysisCase cases[] = {
    CASE(shadowing, nested_names, DIAG_NONE),
    CASE(collision, collision, DIAG_NONE),
    CASE(valid_call, function_case, DIAG_NONE),
    CASE(forward_call, function_case, DIAG_SEMANTIC),
    CASE(duplicate_parameter, function_case, DIAG_SEMANTIC),
    CASE(shadow_function, function_case, DIAG_SEMANTIC),
    CASE(argument_type, function_case, DIAG_SEMANTIC),
    CASE(argument_count, function_case, DIAG_SEMANTIC),
    CASE(wrong_return, function_case, DIAG_SEMANTIC),
    CASE(empty_return, function_case, DIAG_SEMANTIC),
    CASE(string_array, array_case, DIAG_NONE),
    CASE(index_type, array_case, DIAG_SEMANTIC),
    CASE(partial_array, array_case, DIAG_SEMANTIC),
    CASE(zero_size, array_case, DIAG_SEMANTIC),
    CASE(missing_main, program_case, DIAG_SEMANTIC),
    CASE(main_type, program_case, DIAG_SEMANTIC),
    CASE(early_reference, program_case, DIAG_SEMANTIC),
    CASE(duplicate, program_case, DIAG_SEMANTIC),
    CASE(zero_denominator, program_case, DIAG_SEMANTIC),
    CASE(void_return_value, program_case, DIAG_SEMANTIC),
    CASE(invalid_assignment, program_case, DIAG_SEMANTIC),
    CASE(break_outside, program_case, DIAG_SEMANTIC),
    CASE(nested_break, program_case, DIAG_NONE),
    CASE(condition_type, program_case, DIAG_SEMANTIC),
};

static int run_case(const AnalysisCase *test)
{
    return test->check(test->name, test->error);
}

TEST_MAIN()

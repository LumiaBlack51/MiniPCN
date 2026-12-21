#include "fixtures.h"

static void scope_storage(void)
{
    AnalyzerState a;
    analyzer_init(&a, NULL, 1);
    CHECK(!a.global && !a.current && a.capacity == 1);
    Scope *outer = scope_create("outer", a.capacity);
    a.global = outer;
    CHECK(outer->slots[0] == NULL);
    Scope *inner = scope_create("inner", 2);
    inner->parent = outer;
    list_append(outer->children, inner);
    Location at = {"fixture", 1, 3};
    Symbol *fn = symbol_create("f", SYMBOL_FUNCTION, type_create(TYPE_NUM, 0, NULL), at);
    fn->owner = outer;
    list_append(outer->symbols, fn);
    list_append(fn->parameters, type_create(TYPE_CHAR, 0, NULL));
    list_append(fn->parameters, type_create(TYPE_NUM, 0, NULL));
    at.line = 7;
    symbol_add_reference(fn, at);
    at.line = 8;
    symbol_add_reference(fn, at);
    CHECK(((Location *)list_at(fn->references, 0))->line == 7);
    CHECK(outer->slots[0] == NULL && inner->parent == outer);
    FILE *file = tmpfile();
    CHECK(file);
    scope_print(file, outer);
    check_output(file, "function f(char, num) : num declared fixture:1:3");
    check_output(file, "refs fixture:7:3 fixture:8:3");
    check_output(file, "  scope inner");
    fclose(file);
    analyzer_destroy(&a);
}

static void state_lifetime(void)
{
    TreeNode *tree = make_node(NODE_PROGRAM, "", 3);
    AnalyzerState a;
    analyzer_init(&a, tree, 5);
    CHECK(a.root == tree && !a.global);
    CHECK(analyzer_error(&a, tree->at, "test") == STATUS_ERROR);
    CHECK(a.diag.kind == DIAG_SEMANTIC && a.diag.at.line == 3);
    analyzer_destroy(&a);
    CHECK(tree->kind == NODE_PROGRAM);
    tree_destroy(tree);
}

static const InfraCase cases[] = {
    CASE(scope_storage, scope_storage),
    CASE(state_lifetime, state_lifetime),
};

static int run_case(const InfraCase *test)
{
    test->check();
    return 0;
}

TEST_MAIN()

#include "fixtures.h"

static int released;

static void release_item(void *item)
{
    released++;
    free(item);
}

static void containers(void)
{
    List *list = list_create(release_item);
    CHECK(!list_first(list) && !list_at(list, 0));
    const ListNode *first = list_append(list, str_copy_n("abc", 2));
    const ListNode *last = list_append(list, str_copy("def"));
    CHECK(list_size(list) == 2 && list_first(list) == first);
    CHECK(list_next(first) == last && list_next(last) == NULL);
    CHECK(strcmp(list_item(first), "ab") == 0);
    CHECK(strcmp(list_at(list, 1), "def") == 0 && !list_at(list, 2));
    list_destroy(list);
    CHECK(released == 2);
    list = list_create(NULL);
    list_append(list, &released);
    list_destroy(list);
    CHECK(released == 2);
}

static void diagnostics(void)
{
    Diagnostic diag = {0};
    Location at = {"example", 3, 5};
    char msg[] = "first";
    CHECK(diagnostic_set(&diag, DIAG_SYNTAX, at, msg) == STATUS_ERROR);
    msg[0] = 'X';
    diagnostic_set(&diag, DIAG_LEXICAL, at, "second");
    FILE *file = tmpfile();
    CHECK(file);
    diagnostic_print(file, &diag);
    check_output(file, "example:3:5: syntax: first");
    fclose(file);
    diagnostic_clear(&diag);
    CHECK(!diag.message && diag.kind == DIAG_NONE);
}

static void files(void)
{
    Diagnostic diag = {0};
    size_t length;
    char *data = read_source("examples/minimal.pcn", &length, &diag);
    CHECK(data && length == strlen(data) && strstr(data, "void main()"));
    free(data);
    data = read_source(LONG_INPUT_PATH, &length, &diag);
    CHECK(data && length == 9003 && strcmp(data + 9000, "end") == 0);
    free(data);
    CHECK(!read_source("examples/minimal.pcn/missing", &length, &diag));
    CHECK(diag.kind == DIAG_IO && length == 0);
    diagnostic_clear(&diag);
}

static void tree_storage(void)
{
    size_t sizes[] = {3, 4};
    TreeNode *root = make_node(NODE_PROGRAM, "", 1);
    TreeNode *grid = tree_add(root, make_node(NODE_VARIABLE, "grid", 2));
    grid->type = type_create(TYPE_CHAR, 2, sizes);
    sizes[0] = 8;
    CHECK(grid->type->sizes[0] == 3);
    CHECK(tree_child(root, 0) == grid && !tree_child(root, 1));
    FILE *file = tmpfile();
    CHECK(file);
    tree_print(file, root);
    check_output(file, "  NODE_VARIABLE grid : char[3][4] @ fixture:2:1");
    fclose(file);
    tree_destroy(root);
}

static const InfraCase cases[] = {
    CASE(containers, containers),
    CASE(diagnostics, diagnostics),
    CASE(files, files),
    CASE(tree_storage, tree_storage),
};

static int run_case(const InfraCase *test)
{
    test->check();
    return 0;
}

TEST_MAIN()

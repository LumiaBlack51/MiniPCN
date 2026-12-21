#include "fixtures.h"

List *make_tokens(const TokenSpec *specs, size_t count)
{
    List *tokens = token_list_create();
    for (size_t i = 0; i < count; i++)
    {
        Location at = {"fixture", specs[i].line, specs[i].column};
        list_append(tokens, token_create(specs[i].type, specs[i].text, at));
    }
    return tokens;
}

void check_tokens(const List *tokens, const TokenSpec *specs, size_t count)
{
    CHECK(list_size(tokens) == count);
    const ListNode *it = list_first(tokens);
    for (size_t i = 0; i < count; i++)
    {
        const Token *token = list_item(it);
        const TokenSpec *spec = &specs[i];
        CHECK(token && token->type == spec->type);
        CHECK(strcmp(token->lexeme, spec->text) == 0);
        CHECK(strcmp(token->at.file, "fixture") == 0);
        CHECK(token->at.line == spec->line && token->at.column == spec->column);
        it = list_next(it);
    }
}

TreeNode *make_node(NodeKind kind, const char *text, size_t line)
{
    return tree_create(kind, text, (Location){"fixture", line, 1});
}

TreeNode *make_typed(NodeKind kind, const char *text, size_t line, ValueType base)
{
    TreeNode *node = make_node(kind, text, line);
    node->type = type_create(base, 0, NULL);
    return node;
}

void check_tree(const TreeNode *actual, const TreeNode *expected)
{
    CHECK(actual && actual->kind == expected->kind);
    CHECK(strcmp(actual->text, expected->text) == 0);
    if (expected->type)
    {
        CHECK(actual->type && actual->type->base == expected->type->base);
        CHECK(actual->type->rank == expected->type->rank);
        for (size_t i = 0; i < expected->type->rank; i++)
        {
            CHECK(actual->type->sizes[i] == expected->type->sizes[i]);
        }
    }
    CHECK(list_size(actual->children) == list_size(expected->children));
    for (size_t i = 0; i < list_size(expected->children); i++)
    {
        check_tree(tree_child(actual, i), tree_child(expected, i));
    }
}

int check_result(Status status, const Diagnostic *diag, DiagnosticKind expected)
{
    if (status == STATUS_NOT_IMPLEMENTED)
    {
        fputs("PENDING: NOT_IMPLEMENTED\n", stderr);
        return 77;
    }
    if (diag->kind != expected)
    {
        diagnostic_print(stderr, diag);
    }
    CHECK(diag->kind == expected);
    if (expected == DIAG_NONE)
    {
        CHECK(status == STATUS_OK);
    }
    else
    {
        CHECK(status == STATUS_ERROR);
        CHECK(diag->at.file && diag->at.line && diag->at.column);
        CHECK(diag->message && diag->message[0]);
    }
    return 0;
}

void check_output(FILE *file, const char *part)
{
    CHECK(fseek(file, 0, SEEK_END) == 0);
    long length = ftell(file);
    CHECK(length >= 0);
    rewind(file);
    char *data = mem_alloc((size_t)length + 1, 1);
    CHECK(fread(data, 1, (size_t)length, file) == (size_t)length);
    CHECK(strstr(data, part));
    free(data);
}

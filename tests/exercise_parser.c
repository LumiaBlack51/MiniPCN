#include "fixtures.h"

typedef struct
{
    const char *name;
    const TokenSpec *tokens;
    size_t count;
    bool expression;
    DiagnosticKind error;
    TreeNode *(*expected)(void);
} ParseCase;

static const TokenSpec program[] = {
    {TOK_VOID, "void", 1, 1},    {TOK_ID, "main", 1, 6},    {TOK_LPAREN, "(", 1, 10},
    {TOK_VOID, "void", 1, 11},   {TOK_RPAREN, ")", 1, 15},  {TOK_LBRACE, "{", 1, 16},
    {TOK_RBRACE, "}", 1, 17},    {TOK_CHAR, "char", 2, 1},  {TOK_ID, "grid", 2, 6},
    {TOK_LBRACKET, "[", 2, 10},  {TOK_INTEGER, "3", 2, 11}, {TOK_RBRACKET, "]", 2, 12},
    {TOK_LBRACKET, "[", 2, 13},  {TOK_INTEGER, "4", 2, 14}, {TOK_RBRACKET, "]", 2, 15},
    {TOK_SEMICOLON, ";", 2, 16}, {TOK_EOF, "", 2, 17}};

static TreeNode *program_tree(void)
{
    TreeNode *root = make_node(NODE_PROGRAM, "", 1);
    TreeNode *fn = tree_add(root, make_typed(NODE_FUNCTION, "main", 1, TYPE_VOID));
    tree_add(fn, make_node(NODE_BLOCK, "", 1));
    TreeNode *grid = tree_add(root, make_node(NODE_VARIABLE, "grid", 2));
    grid->type = type_create(TYPE_CHAR, 2, (size_t[]){3, 4});
    return root;
}

static const TokenSpec variables[] = {
    {TOK_NUM, "num", 1, 1},     {TOK_ID, "x", 1, 5},        {TOK_SEMICOLON, ";", 1, 6},
    {TOK_CHAR, "char", 2, 1},   {TOK_ID, "grid", 2, 6},     {TOK_LBRACKET, "[", 2, 10},
    {TOK_INTEGER, "03", 2, 11}, {TOK_RBRACKET, "]", 2, 13}, {TOK_LBRACKET, "[", 2, 14},
    {TOK_INTEGER, "4", 2, 15},  {TOK_RBRACKET, "]", 2, 16}, {TOK_SEMICOLON, ";", 2, 17},
    {TOK_EOF, "", 2, 18}};

static TreeNode *variables_tree(void)
{
    TreeNode *root = make_node(NODE_PROGRAM, "", 1);
    tree_add(root, make_typed(NODE_VARIABLE, "x", 1, TYPE_NUM));
    TreeNode *grid = tree_add(root, make_node(NODE_VARIABLE, "grid", 2));
    grid->type = type_create(TYPE_CHAR, 2, (size_t[]){3, 4});
    return root;
}

static const TokenSpec bad_parameter[] = {{TOK_VOID, "void", 1, 1}, {TOK_ID, "f", 1, 6},
                                          {TOK_LPAREN, "(", 1, 7},  {TOK_NUM, "num", 1, 8},
                                          {TOK_ID, "x", 1, 12},     {TOK_COMMA, ",", 1, 13},
                                          {TOK_RPAREN, ")", 1, 14}, {TOK_LBRACE, "{", 1, 16},
                                          {TOK_RBRACE, "}", 1, 17}, {TOK_EOF, "", 1, 18}};

static const TokenSpec subtraction[] = {{TOK_ID, "a", 1, 1}, {TOK_MINUS, "-", 1, 2},
                                        {TOK_ID, "b", 1, 3}, {TOK_MINUS, "-", 1, 4},
                                        {TOK_ID, "c", 1, 5}, {TOK_EOF, "", 1, 6}};

static TreeNode *subtraction_tree(void)
{
    TreeNode *root = make_node(NODE_BINARY, "-", 1);
    TreeNode *left = tree_add(root, make_node(NODE_BINARY, "-", 1));
    tree_add(left, make_node(NODE_NAME, "a", 1));
    tree_add(left, make_node(NODE_NAME, "b", 1));
    tree_add(root, make_node(NODE_NAME, "c", 1));
    return root;
}

static const TokenSpec assignment[] = {{TOK_ID, "a", 1, 1},    {TOK_ASSIGN, "=", 1, 2},
                                       {TOK_ID, "b", 1, 3},    {TOK_ASSIGN, "=", 1, 4},
                                       {TOK_MINUS, "-", 1, 5}, {TOK_RATIONAL, "3|4", 1, 6},
                                       {TOK_EOF, "", 1, 9}};

static TreeNode *assignment_tree(void)
{
    TreeNode *root = make_node(NODE_ASSIGN, "=", 1);
    tree_add(root, make_node(NODE_NAME, "a", 1));
    TreeNode *right = tree_add(root, make_node(NODE_ASSIGN, "=", 1));
    tree_add(right, make_node(NODE_NAME, "b", 1));
    TreeNode *negative = tree_add(right, make_node(NODE_UNARY, "-", 1));
    tree_add(negative, make_node(NODE_RATIONAL, "3|4", 1));
    return root;
}

static const TokenSpec mixed[] = {{TOK_INTEGER, "1", 1, 1}, {TOK_PLUS, "+", 1, 2},
                                  {TOK_INTEGER, "2", 1, 3}, {TOK_STAR, "*", 1, 4},
                                  {TOK_INTEGER, "3", 1, 5}, {TOK_EOF, "", 1, 6}};

static TreeNode *mixed_tree(void)
{
    TreeNode *root = make_node(NODE_BINARY, "+", 1);
    tree_add(root, make_node(NODE_INTEGER, "1", 1));
    TreeNode *product = tree_add(root, make_node(NODE_BINARY, "*", 1));
    tree_add(product, make_node(NODE_INTEGER, "2", 1));
    tree_add(product, make_node(NODE_INTEGER, "3", 1));
    return root;
}

static const TokenSpec empty[] = {{TOK_EOF, "", 1, 1}};
static const TokenSpec missing_semi[] = {
    {TOK_NUM, "num", 1, 1}, {TOK_ID, "x", 1, 5}, {TOK_EOF, "", 1, 6}};
static const TokenSpec prototype[] = {{TOK_NUM, "num", 1, 1},     {TOK_ID, "f", 1, 5},
                                      {TOK_LPAREN, "(", 1, 6},    {TOK_RPAREN, ")", 1, 7},
                                      {TOK_SEMICOLON, ";", 1, 8}, {TOK_EOF, "", 1, 9}};
static const TokenSpec missing_index[] = {
    {TOK_ID, "a", 1, 1}, {TOK_LBRACKET, "[", 1, 2}, {TOK_RBRACKET, "]", 1, 3}, {TOK_EOF, "", 1, 4}};
static const TokenSpec bad_call[] = {{TOK_ID, "f", 1, 1},     {TOK_LPAREN, "(", 1, 2},
                                     {TOK_ID, "x", 1, 3},     {TOK_COMMA, ",", 1, 4},
                                     {TOK_RPAREN, ")", 1, 5}, {TOK_EOF, "", 1, 6}};
static const TokenSpec missing_braces[] = {
    {TOK_VOID, "void", 1, 1},     {TOK_ID, "main", 1, 6},      {TOK_LPAREN, "(", 1, 10},
    {TOK_RPAREN, ")", 1, 11},     {TOK_LBRACE, "{", 1, 12},    {TOK_IF, "if", 2, 1},
    {TOK_LPAREN, "(", 2, 3},      {TOK_INTEGER, "1", 2, 4},    {TOK_RPAREN, ")", 2, 5},
    {TOK_RETURN, "return", 2, 7}, {TOK_SEMICOLON, ";", 2, 13}, {TOK_RBRACE, "}", 3, 1},
    {TOK_EOF, "", 3, 2}};

static const ParseCase cases[] = {
    CASE(function_array, program, COUNT(program), false, DIAG_NONE, program_tree),
    CASE(variables, variables, COUNT(variables), false, DIAG_NONE, variables_tree),
    CASE(parameter_trailing_comma, bad_parameter, COUNT(bad_parameter), false, DIAG_SYNTAX, NULL),
    CASE(subtraction, subtraction, COUNT(subtraction), true, DIAG_NONE, subtraction_tree),
    CASE(assignment, assignment, COUNT(assignment), true, DIAG_NONE, assignment_tree),
    CASE(mixed, mixed, COUNT(mixed), true, DIAG_NONE, mixed_tree),
    CASE(empty_program, empty, COUNT(empty), false, DIAG_SYNTAX, NULL),
    CASE(missing_semi, missing_semi, COUNT(missing_semi), false, DIAG_SYNTAX, NULL),
    CASE(prototype, prototype, COUNT(prototype), false, DIAG_SYNTAX, NULL),
    CASE(missing_index, missing_index, COUNT(missing_index), true, DIAG_SYNTAX, NULL),
    CASE(trailing_comma, bad_call, COUNT(bad_call), true, DIAG_SYNTAX, NULL),
    CASE(unbraced_if, missing_braces, COUNT(missing_braces), false, DIAG_SYNTAX, NULL),
};

static int run_case(const ParseCase *test)
{
    List *tokens = make_tokens(test->tokens, test->count);
    ParserState state;
    parser_init(&state, tokens);
    TreeNode *expression = NULL;
    Status status = test->expression ? parse_expression(&state, &expression) : parser_run(&state);
    int result = check_result(status, &state.diag, test->error);
    if (!result && test->expected)
    {
        CHECK(parser_eof(&state));
        TreeNode *expected = test->expected();
        check_tree(test->expression ? expression : state.root, expected);
        tree_destroy(expected);
    }
    tree_destroy(expression);
    parser_destroy(&state);
    list_destroy(tokens);
    return result;
}

TEST_MAIN()

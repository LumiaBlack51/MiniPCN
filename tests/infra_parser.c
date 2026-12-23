#include "fixtures.h"

static void navigation(void)
{
    const TokenSpec specs[] = {
        {TOK_ID, "x", 1, 1}, {TOK_SEMICOLON, ";", 1, 2}, {TOK_EOF, "", 2, 1}};
    List *tokens = make_tokens(specs, COUNT(specs));
    ParserState p;
    parser_init(&p, tokens);
    CHECK(!parser_eof(&p) && parser_check(&p, TOK_ID));
    CHECK(parser_peek_next(&p)->type == TOK_SEMICOLON);
    CHECK(!parser_match(&p, TOK_IF));
    CHECK(parser_advance(&p) == list_at(tokens, 0));
    CHECK(parser_position(&p).column == 2);
    CHECK(parser_expect(&p, TOK_SEMICOLON, "missing") == STATUS_OK);
    CHECK(parser_eof(&p) && parser_position(&p).line == 2);
    CHECK(!parser_peek_next(&p) && parser_match(&p, TOK_EOF));
    CHECK(parser_advance(&p) == parser_peek(&p));
    p.root = make_node(NODE_PROGRAM, "", 1);
    parser_destroy(&p);
    check_tokens(tokens, specs, COUNT(specs));
    list_destroy(tokens);
}

static void mismatch(void)
{
    const TokenSpec eof = {TOK_EOF, "", 3, 4};
    List *tokens = make_tokens(&eof, 1);
    ParserState p;
    parser_init(&p, tokens);
    CHECK(parser_expect(&p, TOK_ID, "missing") == STATUS_ERROR);
    CHECK(p.diag.kind == DIAG_SYNTAX && p.diag.at.column == 4);
    CHECK(parser_eof(&p) && !p.root);
    parser_destroy(&p);
    list_destroy(tokens);
}

static void cst_terminals(void)
{
    const TokenSpec specs[] = {
        {TOK_ID, "x", 1, 1}, {TOK_SEMICOLON, ";", 1, 2}, {TOK_EOF, "", 1, 3}};
    List *tokens = make_tokens(specs, COUNT(specs));
    ParserState p;
    parser_init(&p, tokens);
    CstNode *node = cst_create("Example", parser_position(&p));

    CHECK(cst_expect(&p, node, TOK_ID, "expected identifier") == STATUS_OK);
    const CstNode *leaf = list_at(node->children, 0);
    CHECK(leaf->token == list_at(tokens, 0));
    CHECK(parser_check(&p, TOK_SEMICOLON));
    CHECK(cst_expect(&p, node, TOK_ID, "expected identifier") == STATUS_ERROR);
    CHECK(list_size(node->children) == 1);
    CHECK(parser_check(&p, TOK_SEMICOLON) && p.diag.at.column == 2);

    cst_destroy(node);
    parser_destroy(&p);
    check_tokens(tokens, specs, COUNT(specs));
    list_destroy(tokens);
}

static void scalar_program_cst(void)
{
    const TokenSpec specs[] = {{TOK_NUM, "num", 1, 1},     {TOK_ID, "x", 1, 5},
                               {TOK_SEMICOLON, ";", 1, 6}, {TOK_CHAR, "char", 2, 1},
                               {TOK_ID, "c", 2, 6},        {TOK_SEMICOLON, ";", 2, 7},
                               {TOK_EOF, "", 2, 8}};
    List *tokens = make_tokens(specs, COUNT(specs));
    ParserState p;
    parser_init(&p, tokens);
    CstNode *program;
    CHECK(parse_program_cst(&p, &program) == STATUS_OK && parser_eof(&p));
    CHECK(strcmp(program->rule, "Program") == 0 && list_size(program->children) == 3);
    const CstNode *first = list_at(program->children, 0);
    const CstNode *more = list_at(program->children, 1);
    const CstNode *eof = list_at(program->children, 2);
    CHECK(strcmp(first->rule, "TopLevel") == 0 && list_size(first->children) == 3);
    const CstNode *type = list_at(first->children, 0);
    const CstNode *name = list_at(first->children, 1);
    const CstNode *tail = list_at(first->children, 2);
    CHECK(strcmp(type->rule, "AllType") == 0 && name->token == list_at(tokens, 1));
    CHECK(strcmp(tail->rule, "DeclarationTail") == 0 && list_size(tail->children) == 2);
    const CstNode *dimension = list_at(tail->children, 0);
    CHECK(strcmp(dimension->rule, "Dimension") == 0 && list_size(dimension->children) == 0);
    CHECK(strcmp(more->rule, "MoreTopLevels") == 0 && list_size(more->children) == 2);
    const CstNode *next = list_at(more->children, 1);
    CHECK(strcmp(next->rule, "MoreTopLevels") == 0 && list_size(next->children) == 0);
    CHECK(eof->token == list_at(tokens, 6));
    cst_destroy(program);
    parser_destroy(&p);
    list_destroy(tokens);
}

static const InfraCase cases[] = {
    CASE(navigation, navigation),
    CASE(mismatch, mismatch),
    CASE(cst_terminals, cst_terminals),
    CASE(scalar_program_cst, scalar_program_cst),
};

static int run_case(const InfraCase *test)
{
    test->check();
    return 0;
}

TEST_MAIN()

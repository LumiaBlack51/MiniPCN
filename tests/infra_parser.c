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

static const InfraCase cases[] = {
    CASE(navigation, navigation),
    CASE(mismatch, mismatch),
};

static int run_case(const InfraCase *test)
{
    test->check();
    return 0;
}

TEST_MAIN()

#include "fixtures.h"

static void positions(void)
{
    ScannerState s;
    const char input[] = "X\t\r\nY\n";
    scanner_init(&s, "fixture", input, sizeof(input) - 1);
    CHECK(scanner_position(&s).column == 1 && scanner_position(&s).line == 1);
    CHECK(scanner_peek(&s) == 'X' && scanner_peek_next(&s) == '\t');
    CHECK(!scanner_match(&s, 'x') && s.offset == 0);
    CHECK(scanner_expect(&s, 'X', "X") == STATUS_OK);
    CHECK(scanner_match(&s, '\t') && s.at.column == 3);
    CHECK(scanner_advance(&s) == '\r' && scanner_advance(&s) == '\n');
    CHECK(s.at.line == 2 && s.at.column == 1 && scanner_check(&s, 'Y'));
    CHECK(scanner_advance(&s) == 'Y' && scanner_peek_next(&s) == EOF);
    CHECK(scanner_match(&s, '\n') && scanner_eof(&s));
    CHECK(scanner_advance(&s) == EOF && s.at.line == 3 && s.at.column == 1);
    CHECK(!scanner_match(&s, EOF));
    CHECK(scanner_expect(&s, '!', "missing") == STATUS_ERROR);
    CHECK(s.diag.kind == DIAG_LEXICAL && s.diag.at.line == 3);
    scanner_destroy(&s);
}

static void byte_bounds(void)
{
    ScannerState s;
    scanner_init(&s, "fixture", "", 0);
    CHECK(scanner_eof(&s) && scanner_peek_next(&s) == EOF);
    scanner_destroy(&s);
    scanner_init(&s, "fixture", "\0\xff", 2);
    CHECK(scanner_advance(&s) == 0 && scanner_advance(&s) == 255);
    CHECK(scanner_advance(&s) == EOF && s.offset == 2);
    scanner_destroy(&s);
}

static void token_storage(void)
{
    char name[] = "Id";
    List *tokens = token_list_create();
    list_append(tokens, token_create(TOK_ID, name, (Location){"fixture", 1, 2}));
    name[0] = 'x';
    const TokenSpec expected[] = {{TOK_ID, "Id", 1, 2}};
    check_tokens(tokens, expected, COUNT(expected));
    FILE *file = tmpfile();
    CHECK(file);
    token_list_print(file, tokens);
    check_output(file, "fixture:1:2  TOK_ID");
    check_output(file, "Id\n");
    fclose(file);
    list_destroy(tokens);
}

static const InfraCase cases[] = {
    CASE(positions, positions),
    CASE(byte_bounds, byte_bounds),
    CASE(token_storage, token_storage),
};

static int run_case(const InfraCase *test)
{
    test->check();
    return 0;
}

TEST_MAIN()

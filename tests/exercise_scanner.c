#include "fixtures.h"

typedef struct
{
    const char *name;
    bool keyword_only;
    const char *input;
    const TokenSpec *expected;
    size_t count;
} ScanCase;

static const TokenSpec empty[] = {{TOK_EOF, "", 1, 1}};
static const TokenSpec comment[] = {{TOK_EOF, "", 1, 6}};
static const TokenSpec names[] = {{TOK_WHILE, "while", 1, 1},
                                  {TOK_ID, "whileCount", 1, 7},
                                  {TOK_ID, "While", 1, 18},
                                  {TOK_ID, "_9", 1, 24},
                                  {TOK_EOF, "", 1, 26}};
static const TokenSpec numbers[] = {{TOK_MINUS, "-", 1, 1},
                                    {TOK_RATIONAL, "3|4", 1, 2},
                                    {TOK_INTEGER, "007", 1, 6},
                                    {TOK_RATIONAL, "2|00", 1, 10},
                                    {TOK_EOF, "", 1, 14}};
static const TokenSpec operators[] = {{TOK_SLASH, "/", 1, 1}, {TOK_INT_DIV, "//", 1, 3},
                                      {TOK_LE, "<=", 1, 6},   {TOK_LT, "<", 1, 8},
                                      {TOK_GE, ">=", 1, 10},  {TOK_GT, ">", 1, 12},
                                      {TOK_EQ, "==", 1, 14},  {TOK_ASSIGN, "=", 1, 16},
                                      {TOK_NE, "!=", 1, 18},  {TOK_EOF, "", 1, 20}};
static const TokenSpec literals[] = {{TOK_CHARACTER, "'#'", 1, 1},
                                     {TOK_STRING_LITERAL, "\"#\"", 1, 5},
                                     {TOK_STRING_LITERAL, "\"\"", 2, 2},
                                     {TOK_EOF, "", 2, 4}};
static const TokenSpec escapes[] = {{TOK_CHARACTER, "'\\n'", 1, 1},
                                    {TOK_CHARACTER, "'\\''", 1, 6},
                                    {TOK_STRING_LITERAL, "\"\\r\\t\\0\\\\\\\"\"", 1, 11},
                                    {TOK_EOF, "", 1, 23}};
static const TokenSpec reserved[] = {
    {TOK_NUM, "num", 1, 1},      {TOK_CHAR, "char", 1, 5},      {TOK_STRING, "string", 1, 10},
    {TOK_VOID, "void", 1, 17},   {TOK_IF, "if", 1, 22},         {TOK_ELIF, "elif", 1, 25},
    {TOK_ELSE, "else", 1, 30},   {TOK_DO, "do", 1, 35},         {TOK_FOR, "for", 1, 38},
    {TOK_BREAK, "break", 1, 42}, {TOK_RETURN, "return", 1, 48}, {TOK_EOF, "", 1, 54}};

static const ScanCase cases[] = {
    CASE(keyword_exact, true, "while", &names[0], 1),
    CASE(keyword_prefix, true, "whileCount", &names[1], 1),
    CASE(keyword_case, true, "While", &names[2], 1),
    CASE(empty, false, "", empty, COUNT(empty)),
    CASE(comment_at_eof, false, "# EOF", comment, COUNT(comment)),
    CASE(keyword_boundary, false, "while whileCount While _9", names, COUNT(names)),
    CASE(reserved_words, false, "num char string void if elif else do for break return", reserved,
         COUNT(reserved)),
    CASE(negative_rational, false, "-3|4 007 2|00", numbers, COUNT(numbers)),
    CASE(longest_match, false, "/ // <=< >=> === !=", operators, COUNT(operators)),
    CASE(comments_crlf, false, "'#' \"#\" # tail\r\n\t\"\"", literals, COUNT(literals)),
    CASE(escapes, false, "'\\n' '\\'' \"\\r\\t\\0\\\\\\\"\"", escapes, COUNT(escapes)),
    CASE(empty_character, false, "''", NULL, 0),
    CASE(long_character, false, "'ab'", NULL, 0),
    CASE(unknown_escape, false, "\"\\q\"", NULL, 0),
    CASE(raw_newline, false, "\"a\nb\"", NULL, 0),
    CASE(unclosed_string, false, "\"abc", NULL, 0),
    CASE(unclosed_character, false, "'x", NULL, 0),
    CASE(digit_suffix, false, "12abc", NULL, 0),
    CASE(rational_suffix, false, "1|2_x", NULL, 0),
    CASE(missing_denominator, false, "3|", NULL, 0),
    CASE(double_bar, false, "3||4", NULL, 0),
    CASE(detached_bar, false, "3 | 4", NULL, 0),
    CASE(bang, false, "!", NULL, 0),
    CASE(float_literal, false, "3.5", NULL, 0),
    CASE(hex_literal, false, "0xff", NULL, 0),
    CASE(scientific, false, "1e3", NULL, 0),
    CASE(non_ascii, false, "\xc3\xa9", NULL, 0),
};

static int run_case(const ScanCase *test)
{
    ScannerState state;
    scanner_init(&state, "fixture", test->input, strlen(test->input));
    if (test->keyword_only)
    {
        TokenType actual = TOK_EOF;
        Status status = scanner_keyword(&state, test->input, &actual);
        int result = check_result(status, &state.diag, DIAG_NONE);
        if (!result)
        {
            CHECK(actual == test->expected->type);
        }
        scanner_destroy(&state);
        return result;
    }
    Status status = scanner_run(&state);
    int result = check_result(status, &state.diag, test->expected ? DIAG_NONE : DIAG_LEXICAL);
    if (!result && test->expected)
    {
        CHECK(scanner_eof(&state));
        check_tokens(state.tokens, test->expected, test->count);
    }
    scanner_destroy(&state);
    return result;
}

TEST_MAIN()

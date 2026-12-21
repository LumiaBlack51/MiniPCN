#ifndef MINIPCN_FIXTURES_H
#define MINIPCN_FIXTURES_H

#include "pipeline.h"

#include <stdlib.h>
#include <string.h>

/* Count elements of a fixed array. */
#define COUNT(array) (sizeof(array) / sizeof((array)[0]))
/* Name one data row for the executable and CTest. */
#define CASE(name, ...)                                                                            \
    {                                                                                              \
        #name, __VA_ARGS__                                                                         \
    }
/* Fail even under NDEBUG. A failure terminates this single-case process. */
#define CHECK(condition)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(condition))                                                                          \
        {                                                                                          \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition);          \
            exit(EXIT_FAILURE);                                                                    \
        }                                                                                          \
    } while (0)

/* Define a runner for the local cases array and its run_case callback. */
#define TEST_MAIN()                                                                                \
    int main(int argc, char **argv)                                                                \
    {                                                                                              \
        for (size_t i = 0; i < COUNT(cases); i++)                                                  \
        {                                                                                          \
            if (argc == 2 && strcmp(argv[1], cases[i].name) == 0)                                  \
            {                                                                                      \
                return run_case(&cases[i]);                                                        \
            }                                                                                      \
        }                                                                                          \
        fputs("Pass one registered case name, or use CTest.\n", stderr);                           \
        return EXIT_FAILURE;                                                                       \
    }

/* A manually specified token, also usable as a scanner expectation. */
typedef struct
{
    TokenType type;
    const char *text;
    size_t line;
    size_t column;
} TokenSpec;

/* A named infrastructure check. The runner owns no data. */
typedef struct
{
    const char *name;
    void (*check)(void);
} InfraCase;

/* Return an owned list from count explicit specs, including the supplied EOF. */
List *make_tokens(const TokenSpec *specs, size_t count);
/* Compare borrowed tokens with count exact spellings, positions and categories. */
void check_tokens(const List *tokens, const TokenSpec *specs, size_t count);
/* Return an owned node at line:1 in the fixture source. Copies text. */
TreeNode *make_node(NodeKind kind, const char *text, size_t line);
/* Return an owned typed node with a scalar or function return type. */
TreeNode *make_typed(NodeKind kind, const char *text, size_t line, ValueType base);
/* Check ordered structure, spelling and declared types. Borrow both trees. */
void check_tree(const TreeNode *actual, const TreeNode *expected);
/* Require OK with no error or ERROR with the specified category and location.
 * An explicit TODO returns the CTest skip code. No resources are transferred. */
int check_result(Status status, const Diagnostic *diag, DiagnosticKind expected);
/* Require that borrowed, seekable output contains the supplied substring. */
void check_output(FILE *file, const char *part);

#endif

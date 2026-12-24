#ifndef MINIPCN_ANALYZER_STATE_H
#define MINIPCN_ANALYZER_STATE_H

#include "analyzer/scope.h"

/* Borrows the input tree and current scope. Owns global and the first error.
 * Tree links to scopes and symbols are valid only while global is alive. */
typedef struct
{
    TreeNode *root;
    Scope *global;
    Scope *current;
    size_t capacity;
    Diagnostic diag;
    const TreeNode *function;
    size_t loop_depth;
} AnalyzerState;

/* Initialize fresh state with a borrowed tree and positive initial capacity.
 * No scopes are created. The tree may be NULL for isolated table tests. */
void analyzer_init(AnalyzerState *state, TreeNode *root, size_t capacity);
/* Release scopes and diagnostics. The caller still owns the tree. */
void analyzer_destroy(AnalyzerState *state);
/* Copy the first semantic error at the supplied location and return STATUS_ERROR. */
Status analyzer_error(AnalyzerState *state, Location at, const char *message);

#endif

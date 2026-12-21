#include "analyzer/state.h"

#include <assert.h>

void analyzer_init(AnalyzerState *state, TreeNode *root, size_t capacity)
{
    assert(capacity > 0);
    *state = (AnalyzerState){.root = root, .capacity = capacity};
}

void analyzer_destroy(AnalyzerState *state)
{
    scope_destroy(state->global);
    diagnostic_clear(&state->diag);
    *state = (AnalyzerState){0};
}

Status analyzer_error(AnalyzerState *state, Location at, const char *message)
{
    return diagnostic_set(&state->diag, DIAG_SEMANTIC, at, message);
}

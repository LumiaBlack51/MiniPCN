#ifndef MINIPCN_ANALYZER_H
#define MINIPCN_ANALYZER_H

#include "analyzer/state.h"

/* All inputs and state are borrowed unless a transfer is stated.
 * Only STATUS_OK permits reading outputs. Source errors return STATUS_ERROR
 * with a stage diagnostic. Unfinished routines return STATUS_NOT_IMPLEMENTED. */

/* Analyze a fresh program tree. Success provides global, bindings and types. */
Status analyzer_run(AnalyzerState *state);

/* Write a slot index for borrowed name into *out for positive capacity. */
Status analyzer_hash(const char *name, size_t capacity, size_t *out);

/* Open a scope with a copied label and make it current on success. */
Status analyzer_open_scope(AnalyzerState *state, const char *label);

/* Close the current scope, retaining its stored data. Requires an active scope. */
Status analyzer_close_scope(AnalyzerState *state);

/* Transfer symbol to the active scope on success. Caller owns it on failure. */
Status analyzer_insert(AnalyzerState *state, Symbol *symbol);

/* Query only scope. On success *out borrows a symbol or is NULL if absent. */
Status analyzer_lookup_local(const Scope *scope, const char *name, Symbol **out);

/* Query visible declarations. On success *out borrows a symbol or is NULL if absent. */
Status analyzer_lookup(AnalyzerState *state, const char *name, Symbol **out);

/* Build scoped declarations and reference data for the borrowed program tree. */
Status analyzer_build_symbols(AnalyzerState *state);

/* Bind a borrowed use node and record its reference on success. */
Status analyzer_resolve(AnalyzerState *state, TreeNode *use);

/* Check the bound program and annotate expression types on success. */
Status analyzer_check_types(AnalyzerState *state);

/* Validate a borrowed function definition or call. */
Status analyzer_check_function(AnalyzerState *state, TreeNode *node);

/* Validate a borrowed array declaration or use. */
Status analyzer_check_array(AnalyzerState *state, TreeNode *node);

/* Validate a borrowed break statement in its enclosing context. */
Status analyzer_check_break(AnalyzerState *state, TreeNode *node);

/* Validate a borrowed return statement in its enclosing context. */
Status analyzer_check_return(AnalyzerState *state, TreeNode *node);

#endif

#ifndef MINIPCN_SCOPE_H
#define MINIPCN_SCOPE_H

#include "common/tree.h"

/* A declaration's role in its owning scope. */
typedef enum
{
    SYMBOL_VARIABLE,
    SYMBOL_ARRAY,
    SYMBOL_PARAMETER,
    SYMBOL_FUNCTION
} SymbolKind;

/* Passive scope storage. Parent is borrowed. Children and symbols own their
 * entries. Slots are initially NULL. Optional destroy_slot releases slot data
 * only, never the symbols themselves. No list operation updates the table. */
typedef struct Scope
{
    char *name;
    struct Scope *parent;
    List *children;
    List *symbols;
    size_t capacity;
    void **slots;
    DestroyItem destroy_slot;
} Scope;

/* A symbol owns its name, type, ordered TypeInfo parameters and Location
 * references. Owner and all file names are borrowed. */
typedef struct Symbol
{
    char *name;
    SymbolKind kind;
    TypeInfo *type;
    Location declared;
    Scope *owner;
    List *parameters;
    List *references;
} Symbol;

/* Create an unattached scope with copied name and positive capacity. */
Scope *scope_create(const char *name, size_t capacity);
/* Return a scope-owned bucket list that borrows its symbols. */
List *scope_ensure_bucket(Scope *scope, size_t index);
/* Release a scope with its owned tables and children. NULL is safe. */
void scope_destroy(void *item);
/* Create an unattached symbol. Copy name and take ownership of type. */
Symbol *symbol_create(const char *name, SymbolKind kind, TypeInfo *type, Location declared);
/* Add a copy of at to a borrowed symbol's reference data. */
void symbol_add_reference(Symbol *symbol, Location at);
/* Release a symbol and all owned data. NULL is safe. */
void symbol_destroy(void *item);
/* Print borrowed scope contents and descendants in storage order to out. */
void scope_print(FILE *out, const Scope *scope);

#endif

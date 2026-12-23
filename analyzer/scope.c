#include "analyzer/scope.h"

#include <assert.h>
#include <stdlib.h>

static void destroy_bucket(void *item)
{
    list_destroy(item);
}

Scope *scope_create(const char *name, size_t capacity)
{
    assert(capacity > 0);
    Scope *scope = mem_alloc(1, sizeof(*scope));
    scope->name = str_copy(name);
    scope->capacity = capacity;
    scope->slots = mem_alloc(capacity, sizeof(*scope->slots));
    scope->children = list_create(scope_destroy);
    scope->symbols = list_create(symbol_destroy);
    return scope;
}

List *scope_ensure_bucket(Scope *scope, size_t index)
{
    assert(scope && index < scope->capacity);
    assert(!scope->destroy_slot || scope->destroy_slot == destroy_bucket);
    if (!scope->slots[index])
    {
        scope->slots[index] = list_create(NULL);
    }
    scope->destroy_slot = destroy_bucket;
    return scope->slots[index];
}

void scope_destroy(void *item)
{
    Scope *scope = item;
    if (!scope)
    {
        return;
    }
    if (scope->destroy_slot)
    {
        for (size_t i = 0; i < scope->capacity; i++)
        {
            if (scope->slots[i])
            {
                scope->destroy_slot(scope->slots[i]);
            }
        }
    }
    free(scope->slots);
    list_destroy(scope->children);
    list_destroy(scope->symbols);
    free(scope->name);
    free(scope);
}

Symbol *symbol_create(const char *name, SymbolKind kind, TypeInfo *type, Location declared)
{
    Symbol *symbol = mem_alloc(1, sizeof(*symbol));
    symbol->name = str_copy(name);
    symbol->kind = kind;
    symbol->type = type;
    symbol->declared = declared;
    symbol->parameters = list_create(type_destroy);
    symbol->references = list_create(free);
    return symbol;
}

void symbol_add_reference(Symbol *symbol, Location at)
{
    Location *copy = mem_alloc(1, sizeof(*copy));
    *copy = at;
    list_append(symbol->references, copy);
}

void symbol_destroy(void *item)
{
    Symbol *symbol = item;
    if (symbol)
    {
        free(symbol->name);
        type_destroy(symbol->type);
        list_destroy(symbol->parameters);
        list_destroy(symbol->references);
        free(symbol);
    }
}

static void print_location(FILE *out, Location at)
{
    fprintf(out, " %s:%zu:%zu", at.file, at.line, at.column);
}

static void print_symbol(FILE *out, const Symbol *symbol, int indent)
{
    static const char *const kinds[] = {"variable", "array", "parameter", "function"};
    fprintf(out, "%*s%s %s", indent, "", kinds[symbol->kind], symbol->name);
    if (symbol->kind == SYMBOL_FUNCTION)
    {
        fputc('(', out);
        const ListNode *first = list_first(symbol->parameters);
        for (const ListNode *it = first; it; it = list_next(it))
        {
            if (it != first)
            {
                fputs(", ", out);
            }
            type_print(out, list_item(it));
        }
        fputc(')', out);
    }
    fputs(" : ", out);
    type_print(out, symbol->type);
    fputs(" declared", out);
    print_location(out, symbol->declared);
    fputs(" refs", out);
    for (const ListNode *it = list_first(symbol->references); it; it = list_next(it))
    {
        print_location(out, *(Location *)list_item(it));
    }
    fputc('\n', out);
}

static void print_scope(FILE *out, const Scope *scope, int indent)
{
    fprintf(out, "%*sscope %s (capacity %zu)\n", indent, "", scope->name, scope->capacity);
    for (const ListNode *it = list_first(scope->symbols); it; it = list_next(it))
    {
        print_symbol(out, list_item(it), indent + 2);
    }
    for (const ListNode *it = list_first(scope->children); it; it = list_next(it))
    {
        print_scope(out, list_item(it), indent + 2);
    }
}

void scope_print(FILE *out, const Scope *scope)
{
    print_scope(out, scope, 0);
}

#include "common/base.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void allocation_failed(void)
{
    fputs("MiniPCN: allocation failed\n", stderr);
    exit(EXIT_FAILURE);
}

void *mem_alloc(size_t count, size_t size)
{
    void *memory = calloc(count ? count : 1, size ? size : 1);
    if (!memory)
    {
        allocation_failed();
    }
    return memory;
}

char *str_copy_n(const char *data, size_t length)
{
    if (length == SIZE_MAX)
    {
        allocation_failed();
    }
    char *copy = mem_alloc(length + 1, 1);
    memcpy(copy, data, length);
    return copy;
}

char *str_copy(const char *text)
{
    return str_copy_n(text, strlen(text));
}

Status diagnostic_set(Diagnostic *diag, DiagnosticKind kind, Location at, const char *message)
{
    if (diag->kind == DIAG_NONE)
    {
        *diag = (Diagnostic){kind, at, str_copy(message)};
    }
    return STATUS_ERROR;
}

void diagnostic_print(FILE *out, const Diagnostic *diag)
{
    static const char *const labels[] = {"none", "I/O", "lexical", "syntax", "semantic"};
    if (diag->kind != DIAG_NONE)
    {
        fprintf(out, "%s:%zu:%zu: %s: %s\n", diag->at.file, diag->at.line, diag->at.column,
                labels[diag->kind], diag->message);
    }
}

void diagnostic_clear(Diagnostic *diag)
{
    free(diag->message);
    *diag = (Diagnostic){0};
}

char *read_source(const char *path, size_t *length, Diagnostic *diag)
{
    *length = 0;
    Location start = {path, 1, 1};
    FILE *file = fopen(path, "rb");
    if (!file)
    {
        diagnostic_set(diag, DIAG_IO, start, "cannot open source file");
        return NULL;
    }

    size_t capacity = 4096;
    size_t used = 0;
    char *bytes = mem_alloc(capacity, 1);
    for (;;)
    {
        size_t n = fread(bytes + used, 1, capacity - used - 1, file);
        used += n;
        if (used < capacity - 1)
        {
            break;
        }
        if (capacity > SIZE_MAX / 2)
        {
            allocation_failed();
        }
        capacity *= 2;
        char *grown = realloc(bytes, capacity);
        if (!grown)
        {
            allocation_failed();
        }
        bytes = grown;
    }

    bool failed = ferror(file) != 0;
    if (fclose(file) != 0 || failed)
    {
        free(bytes);
        diagnostic_set(diag, DIAG_IO, start, "cannot read source file");
        return NULL;
    }
    bytes[used] = '\0';
    *length = used;
    return bytes;
}

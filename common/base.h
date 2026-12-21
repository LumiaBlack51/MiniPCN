#ifndef MINIPCN_BASE_H
#define MINIPCN_BASE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/* A stage result. Only STATUS_OK makes output usable. */
typedef enum
{
    STATUS_OK,
    STATUS_ERROR,
    STATUS_NOT_IMPLEMENTED
} Status;

/* A byte position. The caller keeps file alive for all copies of the location. */
typedef struct
{
    const char *file;
    size_t line;
    size_t column;
} Location;

/* Diagnostic categories are independent of stage completion. */
typedef enum
{
    DIAG_NONE,
    DIAG_IO,
    DIAG_LEXICAL,
    DIAG_SYNTAX,
    DIAG_SEMANTIC
} DiagnosticKind;

/* Zero-initialize before use. The first error owns its message. */
typedef struct
{
    DiagnosticKind kind;
    Location at;
    char *message;
} Diagnostic;

/* Return zeroed, caller-owned storage. Allocation failure is fatal. */
void *mem_alloc(size_t count, size_t size);

/* Copy length bytes from data and append NUL. Free the result with free(). */
char *str_copy_n(const char *data, size_t length);

/* Duplicate a non-null C string. The caller frees the copy. */
char *str_copy(const char *text);

/* Copy the first message and its location into diag. Return STATUS_ERROR. */
Status diagnostic_set(Diagnostic *diag, DiagnosticKind kind, Location at, const char *message);

/* Write an available error to borrowed out, leaving diag unchanged. */
void diagnostic_print(FILE *out, const Diagnostic *diag);

/* Free the message and reset diag to its initial state. */
void diagnostic_clear(Diagnostic *diag);

/* Read path in binary mode. Return owned NUL-terminated bytes and set length
 * excluding the terminator, or return NULL with DIAG_IO. Keep path alive for diag. */
char *read_source(const char *path, size_t *length, Diagnostic *diag);

#endif

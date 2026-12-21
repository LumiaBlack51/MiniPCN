#ifndef MINIPCN_PIPELINE_H
#define MINIPCN_PIPELINE_H

#include "analyzer/analyzer.h"
#include "parser/parser.h"
#include "scanner/scanner.h"

/* A CLI stopping point or the most recently attempted stage. */
typedef enum
{
    STAGE_SCANNER,
    STAGE_PARSER,
    STAGE_ANALYZER
} Stage;

/* Owns all intermediate results. The source and file name stay caller-owned. */
typedef struct
{
    Stage stage;
    ScannerState scanner;
    ParserState parser;
    AnalyzerState analyzer;
} Pipeline;

/* Run through target in fresh storage, stopping at the first non-OK result.
 * Supply length bytes and keep file and source alive until pipeline_destroy. */
Status pipeline_run(Pipeline *pipeline, Stage target, const char *file, const char *source,
                    size_t length);
/* Return the borrowed diagnostic for the last attempted stage. */
const Diagnostic *pipeline_diagnostic(const Pipeline *pipeline);
/* Release all intermediate data after any pipeline_run result. */
void pipeline_destroy(Pipeline *pipeline);

#endif

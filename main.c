#include "pipeline.h"

#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    static const char *const names[] = {"scanner", "parser", "analyzer"};
    Stage target = STAGE_ANALYZER;
    if (argc == 3 && strcmp(argv[1], "scan") == 0)
    {
        target = STAGE_SCANNER;
    }
    else if (argc == 3 && strcmp(argv[1], "parse") == 0)
    {
        target = STAGE_PARSER;
    }
    else if (argc != 3 || strcmp(argv[1], "analyze") != 0)
    {
        fprintf(stderr, "Usage: %s scan|parse|analyze FILE\n", argv[0]);
        return 2;
    }

    Diagnostic diag = {0};
    size_t length;
    char *source = read_source(argv[2], &length, &diag);
    if (!source)
    {
        diagnostic_print(stderr, &diag);
        diagnostic_clear(&diag);
        return 1;
    }

    Pipeline pipeline;
    Status status = pipeline_run(&pipeline, target, argv[2], source, length);
    int result = 0;
    if (status == STATUS_NOT_IMPLEMENTED)
    {
        fprintf(stderr, "%s: NOT_IMPLEMENTED\n", names[pipeline.stage]);
        result = 3;
    }
    else if (status != STATUS_OK)
    {
        const Diagnostic *error = pipeline_diagnostic(&pipeline);
        if (error->kind == DIAG_NONE)
        {
            fprintf(stderr, "%s: invalid stage result or missing diagnostic\n",
                    names[pipeline.stage]);
        }
        diagnostic_print(stderr, error);
        result = 1;
    }
    else if (target == STAGE_SCANNER)
    {
        token_list_print(stdout, pipeline.scanner.tokens);
    }
    else
    {
        tree_print(stdout, pipeline.parser.root);
        if (target == STAGE_ANALYZER)
        {
            scope_print(stdout, pipeline.analyzer.global);
        }
    }
    pipeline_destroy(&pipeline);
    free(source);
    return result;
}

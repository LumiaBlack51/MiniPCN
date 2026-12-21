#include "fixtures.h"

typedef struct
{
    const char *name;
    const char *path;
    Stage stage;
    DiagnosticKind error;
} PipelineCase;

static const PipelineCase cases[] = {
    CASE(minimal, "examples/minimal.pcn", STAGE_ANALYZER, DIAG_NONE),
    CASE(matrix, "examples/matrix.pcn", STAGE_ANALYZER, DIAG_NONE),
    CASE(lexical, "examples/lexical_error.pcn", STAGE_SCANNER, DIAG_LEXICAL),
    CASE(syntax, "examples/syntax_error.pcn", STAGE_PARSER, DIAG_SYNTAX),
    CASE(semantic, "examples/semantic_error.pcn", STAGE_ANALYZER, DIAG_SEMANTIC),
};

static int run_case(const PipelineCase *test)
{
    size_t length;
    Diagnostic diag = {0};
    char *source = read_source(test->path, &length, &diag);
    CHECK(source);
    Pipeline pipeline;
    Status status = pipeline_run(&pipeline, STAGE_ANALYZER, test->path, source, length);
    int result = check_result(status, pipeline_diagnostic(&pipeline), test->error);
    CHECK(pipeline.stage == test->stage || (result && pipeline.stage < test->stage));
    pipeline_destroy(&pipeline);
    free(source);
    return result;
}

TEST_MAIN()

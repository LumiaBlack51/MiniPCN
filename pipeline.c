#include "pipeline.h"

Status pipeline_run(Pipeline *pipeline, Stage target, const char *file, const char *source,
                    size_t length)
{
    *pipeline = (Pipeline){.stage = STAGE_SCANNER};
    ScannerState *scanner = &pipeline->scanner;
    scanner_init(scanner, file, source, length);
    Status status = scanner_run(scanner);
    if (status != STATUS_OK)
    {
        return status;
    }

    size_t count = list_size(scanner->tokens);
    const Token *last = count ? list_at(scanner->tokens, count - 1) : NULL;
    if (!last || last->type != TOK_EOF || scanner->diag.kind != DIAG_NONE)
    {
        return STATUS_ERROR;
    }
    if (target == STAGE_SCANNER)
    {
        return STATUS_OK;
    }

    pipeline->stage = STAGE_PARSER;
    ParserState *parser = &pipeline->parser;
    parser_init(parser, scanner->tokens);
    status = parser_run(parser);
    if (status != STATUS_OK)
    {
        return status;
    }
    if (!parser->root || !parser_eof(parser) || parser->diag.kind != DIAG_NONE)
    {
        return STATUS_ERROR;
    }
    if (target == STAGE_PARSER)
    {
        return STATUS_OK;
    }

    pipeline->stage = STAGE_ANALYZER;
    analyzer_init(&pipeline->analyzer, parser->root, 31);
    status = analyzer_run(&pipeline->analyzer);
    if (status == STATUS_OK &&
        (!pipeline->analyzer.global || pipeline->analyzer.diag.kind != DIAG_NONE))
    {
        return STATUS_ERROR;
    }
    return status;
}

const Diagnostic *pipeline_diagnostic(const Pipeline *pipeline)
{
    switch (pipeline->stage)
    {
        case STAGE_SCANNER:
            return &pipeline->scanner.diag;
        case STAGE_PARSER:
            return &pipeline->parser.diag;
        case STAGE_ANALYZER:
            return &pipeline->analyzer.diag;
    }
    return NULL;
}

void pipeline_destroy(Pipeline *pipeline)
{
    analyzer_destroy(&pipeline->analyzer);
    parser_destroy(&pipeline->parser);
    scanner_destroy(&pipeline->scanner);
}

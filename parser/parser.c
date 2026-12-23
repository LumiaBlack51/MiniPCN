#include "parser/parser.h"

#include <stdlib.h>

static Status parse_top_level(ParserState *state, CstNode **out);
static Status parse_more_top_levels(ParserState *state, CstNode **out);
static Status parse_all_type(ParserState *state, CstNode **out);
static Status parse_declaration_tail(ParserState *state, CstNode **out);
static Status parse_dimension(ParserState *state, CstNode **out);
static Status parse_para_list(ParserState *state, CstNode **out);
static Status parse_block(ParserState *state, CstNode **out);

static Status parse_child(ParserState *state, CstNode *parent,
                          Status (*parse)(ParserState *, CstNode **))
{
    if (!(state && parent && parse))
    {
        return STATUS_ERROR;
    }
    CstNode *child = NULL;
    Status status = parse(state, &child);
    if (status != STATUS_OK)
    {
        return status;
    }
    cst_add(parent, child);
    return status;
}

static Status build_program_ast(const CstNode *syntax, TreeNode **out)
{
    (void)syntax;
    (void)out;
    /* TODO: Convert the program CST to the AST used by the analyzer. */
    return STATUS_NOT_IMPLEMENTED;
}

Status parser_run(ParserState *state)
{
    return parse_program(state, &state->root);
}

Status parse_program(ParserState *state, TreeNode **out)
{
    CstNode *syntax;
    Status status = parse_program_cst(state, &syntax);
    if (status != STATUS_OK)
    {
        return status;
    }
    status = build_program_ast(syntax, out);
    cst_destroy(syntax);
    return status;
}

Status parse_program_cst(ParserState *state, CstNode **out)
{
    CstNode *program = cst_create("Program", parser_position(state));
    Status status = parse_child(state, program, parse_top_level);
    if (status == STATUS_OK)
    {
        status = parse_child(state, program, parse_more_top_levels);
    }
    if (status == STATUS_OK)
    {
        status = cst_expect(state, program, TOK_EOF, "expected end of input");
    }
    if (status != STATUS_OK)
    {
        cst_destroy(program);
        return status;
    }
    *out = program;
    return STATUS_OK;
}

Status parse_declaration(ParserState *state, TreeNode **out)
{
    (void)state;
    (void)out;
    /* TODO: parse_declaration */
    return STATUS_NOT_IMPLEMENTED;
}

Status parse_statement(ParserState *state, TreeNode **out)
{
    (void)state;
    (void)out;
    /* TODO: parse_statement */
    return STATUS_NOT_IMPLEMENTED;
}

Status parse_expression(ParserState *state, TreeNode **out)
{
    (void)state;
    (void)out;
    /* TODO: parse_expression */
    return STATUS_NOT_IMPLEMENTED;
}

static Status parse_top_level(ParserState *state, CstNode **out)
{
    const Token *current = parser_peek(state);
    const TokenType type = current->type;
    Status status;
    CstNode *top = cst_create("TopLevel", parser_position(state));
    if (type == TOK_CHAR || type == TOK_NUM || type == TOK_STRING || type == TOK_VOID)
    {
        status = parse_child(state, top, parse_all_type);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = cst_expect(state, top, TOK_ID, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = parse_child(state, top, parse_declaration_tail);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
    }
    else
    {
        cst_destroy(top);
        return STATUS_ERROR;
    }

    *out = top;
    return status;
}

static Status parse_more_top_levels(ParserState *state, CstNode **out)
{
    const Token *current = parser_peek(state);
    const TokenType type = current->type;
    Status status;
    CstNode *top = cst_create("MoreTopLevels", parser_position(state));
    if (type == TOK_CHAR || type == TOK_NUM || type == TOK_STRING || type == TOK_VOID)
    {
        status = parse_child(state, top, parse_top_level);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = parse_child(state, top, parse_more_top_levels);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
    }
    else if (type == TOK_EOF)
    {
        *out = top;
        return STATUS_OK;
    }
    else
    {
        cst_destroy(top);
        return STATUS_ERROR;
    }
    *out = top;
    return status;
}

static Status parse_all_type(ParserState *state, CstNode **out)
{
    TokenType type = parser_peek(state)->type;
    switch (type)
    {
        case TOK_NUM:
        case TOK_CHAR:
        case TOK_STRING:
        case TOK_VOID:
            break;
        default:
            return diagnostic_set(&state->diag, DIAG_SYNTAX, parser_position(state),
                                  "expected a type");
    }
    CstNode *all_type = cst_create("AllType", parser_position(state));
    Status status = cst_expect(state, all_type, type, "expected a type");
    if (status != STATUS_OK)
    {
        cst_destroy(all_type);
        return status;
    }
    *out = all_type;
    return STATUS_OK;
}

static Status parse_declaration_tail(ParserState *state, CstNode **out)
{
    const Token *current = parser_peek(state);
    const TokenType type = current->type;
    Status status;
    CstNode *top = cst_create("DeclarationTail", parser_position(state));
    if (type == TOK_LBRACKET || type == TOK_SEMICOLON)
    {
        status = parse_child(state, top, parse_dimension);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = cst_expect(state, top, TOK_SEMICOLON, "expected ';' after declaration");
    }
    else if (type == TOK_LPAREN)
    {
        status = cst_expect(state, top, TOK_LPAREN, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = parse_child(state, top, parse_para_list);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = cst_expect(state, top, TOK_RPAREN, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = parse_child(state, top, parse_block);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
    }
    else
    {
        cst_destroy(top);
        return STATUS_ERROR;
    }
    *out = top;
    return status;
}

static Status parse_dimension(ParserState *state, CstNode **out)
{
    const Token *current = parser_peek(state);
    const TokenType type = current->type;
    Status status;
    CstNode *top = cst_create("Dimension", parser_position(state));
    if (type == TOK_LBRACKET)
    {
        status = cst_expect(state, top, TOK_LBRACKET, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = cst_expect(state, top, TOK_INTEGER, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = cst_expect(state, top, TOK_RBRACKET, "");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = parse_child(state, top, parse_dimension);
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
    }else if (type == TOK_SEMICOLON)
    {
        *out = top;
        return STATUS_OK;
    }else
    {
        cst_destroy(top);
        return STATUS_ERROR;
    }
    *out = top;
    return status;
}

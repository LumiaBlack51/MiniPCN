#include "parser/parser.h"
#include "parser/rules.h"

static Status parse_top_level(ParserState *state, CstNode **out);
static Status parse_more_top_levels(ParserState *state, CstNode **out);
static Status parse_all_type(ParserState *state, CstNode **out);
static Status parse_declaration_tail(ParserState *state, CstNode **out);
static Status parse_dimension(ParserState *state, CstNode **out);
static Status parse_para_list(ParserState *state, CstNode **out);
static Status parse_rest_para_list(ParserState *state, CstNode **out);
static Status parse_base_type(ParserState *state, CstNode **out);

Status parse_child(ParserState *state, CstNode *parent, ParseRule parse)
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

Status finish_rule(CstNode *node, CstNode **out, Status status)
{
    if (status == STATUS_OK)
    {
        *out = node;
    }
    else
    {
        cst_destroy(node);
    }
    return status;
}

Status parser_run(ParserState *state)
{
    return parse_program(state, &state->root);
}

static Status parse_ast(ParserState *state, TreeNode **out, ParseRule parse)
{
    CstNode *syntax;
    Status status = parse(state, &syntax);
    if (status != STATUS_OK)
    {
        return status;
    }
    *out = build_ast(syntax);
    cst_destroy(syntax);
    return STATUS_OK;
}

Status parse_program(ParserState *state, TreeNode **out)
{
    return parse_ast(state, out, parse_program_cst);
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
    return parse_ast(state, out, parse_declaration_cst);
}

Status parse_statement(ParserState *state, TreeNode **out)
{
    return parse_ast(state, out, parse_statement_cst);
}

Status parse_expression(ParserState *state, TreeNode **out)
{
    return parse_ast(state, out, parse_expression_cst);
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
        status = cst_expect(state, top, TOK_ID, "expected identifier after type");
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
        return diagnostic_set(&state->diag, DIAG_SYNTAX, current->at, "expected a type");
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
        return diagnostic_set(&state->diag, DIAG_SYNTAX, current->at,
                              "expected a type or end of input");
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
        status = cst_expect(state, top, TOK_LPAREN, "expected '('");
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
        status = cst_expect(state, top, TOK_RPAREN, "expected ')' after parameter list");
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
        return diagnostic_set(&state->diag, DIAG_SYNTAX, current->at,
                              "expected '[', ';' or '(' after identifier");
    }
    return finish_rule(top, out, status);
}

static Status parse_dimension(ParserState *state, CstNode **out)
{
    const Token *current = parser_peek(state);
    const TokenType type = current->type;
    Status status;
    CstNode *top = cst_create("Dimension", parser_position(state));
    if (type == TOK_LBRACKET)
    {
        status = cst_expect(state, top, TOK_LBRACKET, "expected '['");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = cst_expect(state, top, TOK_INTEGER, "expected integer array size");
        if (status != STATUS_OK)
        {
            cst_destroy(top);
            return status;
        }
        status = cst_expect(state, top, TOK_RBRACKET, "expected ']' after array size");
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
    }
    else if (type == TOK_SEMICOLON)
    {
        *out = top;
        return STATUS_OK;
    }
    else
    {
        cst_destroy(top);
        return diagnostic_set(&state->diag, DIAG_SYNTAX, current->at, "expected '[' or ';'");
    }
    *out = top;
    return status;
}

static Status parse_base_type(ParserState *state, CstNode **out)
{
    TokenType type = parser_peek(state)->type;
    if (type != TOK_NUM && type != TOK_CHAR && type != TOK_STRING)
    {
        return diagnostic_set(&state->diag, DIAG_SYNTAX, parser_position(state),
                              "expected num, char or string");
    }

    CstNode *base = cst_create("BaseType", parser_position(state));
    Status status = cst_expect(state, base, type, "expected a base type");
    if (status != STATUS_OK)
    {
        cst_destroy(base);
        return status;
    }
    *out = base;
    return STATUS_OK;
}

/* Both list productions attach BaseType, ID and RestParaList to their own node. */
static Status append_named_parameters(ParserState *state, CstNode *parent)
{
    Status status = parse_child(state, parent, parse_base_type);
    if (status != STATUS_OK)
    {
        return status;
    }
    status = cst_expect(state, parent, TOK_ID, "expected a parameter name");
    if (status != STATUS_OK)
    {
        return status;
    }
    return parse_child(state, parent, parse_rest_para_list);
}

static Status parse_para_list(ParserState *state, CstNode **out)
{
    CstNode *list = cst_create("ParaList", parser_position(state));
    Status status = STATUS_OK;
    if (parser_check(state, TOK_VOID))
    {
        status = cst_expect(state, list, TOK_VOID, "expected void");
    }
    else if (!parser_check(state, TOK_RPAREN))
    {
        status = append_named_parameters(state, list);
    }
    if (status != STATUS_OK)
    {
        cst_destroy(list);
        return status;
    }
    *out = list;
    return STATUS_OK;
}

static Status parse_rest_para_list(ParserState *state, CstNode **out)
{
    CstNode *rest = cst_create("RestParaList", parser_position(state));
    if (!parser_check(state, TOK_RPAREN))
    {
        Status status = cst_expect(state, rest, TOK_COMMA, "expected ',' or ')' after parameter");
        if (status == STATUS_OK)
        {
            status = append_named_parameters(state, rest);
        }
        if (status != STATUS_OK)
        {
            cst_destroy(rest);
            return status;
        }
    }
    *out = rest;
    return STATUS_OK;
}

Status parse_declaration_cst(ParserState *state, CstNode **out)
{
    CstNode *declaration = cst_create("Declaration", parser_position(state));
    Status status = parse_child(state, declaration, parse_base_type);
    if (status == STATUS_OK)
    {
        status = cst_expect(state, declaration, TOK_ID, "expected identifier after type");
    }
    if (status == STATUS_OK)
    {
        status = parse_child(state, declaration, parse_dimension);
    }
    if (status == STATUS_OK)
    {
        status = cst_expect(state, declaration, TOK_SEMICOLON, "expected ';' after declaration");
    }
    return finish_rule(declaration, out, status);
}

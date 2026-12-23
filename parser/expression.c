#include "parser/rules.h"

static Status parse_rest_arguments(ParserState *state, CstNode **out);

static Status append_arguments(ParserState *state, CstNode *parent)
{
    Status status = parse_child(state, parent, parse_expression_cst);
    if (status != STATUS_OK)
    {
        return status;
    }
    return parse_child(state, parent, parse_rest_arguments);
}

Status parse_arg_list(ParserState *state, CstNode **out)
{
    CstNode *list = cst_create("ArgList", parser_position(state));
    Status status = STATUS_OK;
    if (!parser_check(state, TOK_RPAREN))
    {
        status = append_arguments(state, list);
    }
    return finish_rule(list, out, status);
}

static Status parse_rest_arguments(ParserState *state, CstNode **out)
{
    CstNode *rest = cst_create("RestArguments", parser_position(state));
    Status status = STATUS_OK;
    if (!parser_check(state, TOK_RPAREN))
    {
        status = cst_expect(state, rest, TOK_COMMA, "expected ',' or ')' after argument");
        if (status == STATUS_OK)
        {
            status = append_arguments(state, rest);
        }
    }
    return finish_rule(rest, out, status);
}

/* Standalone Call production. Primary uses the left-factored ID CALLINDEX rule. */
Status parse_call(ParserState *state, CstNode **out)
{
    CstNode *call = cst_create("Call", parser_position(state));
    Status status = cst_expect(state, call, TOK_ID, "expected function name");
    if (status == STATUS_OK)
    {
        status = cst_expect(state, call, TOK_LPAREN, "expected '(' after function name");
    }
    if (status == STATUS_OK)
    {
        status = parse_child(state, call, parse_arg_list);
    }
    if (status == STATUS_OK)
    {
        status = cst_expect(state, call, TOK_RPAREN, "expected ')' after arguments");
    }
    return finish_rule(call, out, status);
}

Status parse_rest_index(ParserState *state, CstNode **out)
{
    CstNode *rest = cst_create("RestIndex", parser_position(state));
    TokenType type = parser_peek(state)->type;
    Status status = STATUS_OK;
    if (type == TOK_LBRACKET)
    {
        status = cst_expect(state, rest, TOK_LBRACKET, "expected '['");
        if (status == STATUS_OK)
        {
            status = parse_child(state, rest, parse_expression_cst);
        }
        if (status == STATUS_OK)
        {
            status = cst_expect(state, rest, TOK_RBRACKET, "expected ']' after index");
        }
        if (status == STATUS_OK)
        {
            status = parse_child(state, rest, parse_rest_index);
        }
    }
    else if (!follows_index(type))
    {
        status = diagnostic_set(&state->diag, DIAG_SYNTAX, parser_position(state),
                                "unexpected token after index");
    }
    return finish_rule(rest, out, status);
}

static Status parse_primary(ParserState *state, CstNode **out)
{
    CstNode *primary = cst_create("Primary", parser_position(state));
    TokenType type = parser_peek(state)->type;
    Status status;
    switch (type)
    {
        case TOK_ID:
            status = cst_expect(state, primary, TOK_ID, "expected identifier");
            if (status == STATUS_OK)
            {
                status = parse_child(state, primary, parse_call_index);
            }
            break;
        case TOK_LPAREN:
            status = cst_expect(state, primary, TOK_LPAREN, "expected '('");
            if (status == STATUS_OK)
            {
                status = parse_child(state, primary, parse_expression_cst);
            }
            if (status == STATUS_OK)
            {
                status = cst_expect(state, primary, TOK_RPAREN, "expected ')' after expression");
            }
            break;
        case TOK_INTEGER:
        case TOK_RATIONAL:
        case TOK_STRING_LITERAL:
        case TOK_CHARACTER:
            status = cst_expect(state, primary, type, "expected literal");
            break;
        default:
            status = diagnostic_set(&state->diag, DIAG_SYNTAX, parser_position(state),
                                    "expected an expression");
    }
    return finish_rule(primary, out, status);
}

static Status parse_factor(ParserState *state, CstNode **out)
{
    CstNode *factor = cst_create("Factor", parser_position(state));
    Status status;
    if (parser_check(state, TOK_MINUS))
    {
        status = cst_expect(state, factor, TOK_MINUS, "expected '-'");
        if (status == STATUS_OK)
        {
            status = parse_child(state, factor, parse_factor);
        }
    }
    else
    {
        status = parse_child(state, factor, parse_primary);
    }
    return finish_rule(factor, out, status);
}

/* Each precedence level consists of one operand followed by its tail rule. */
static Status parse_level(ParserState *state, CstNode **out, const char *name, ParseRule operand,
                          ParseRule tail)
{
    CstNode *node = cst_create(name, parser_position(state));
    Status status = parse_child(state, node, operand);
    if (status == STATUS_OK)
    {
        status = parse_child(state, node, tail);
    }
    return finish_rule(node, out, status);
}

/* Preserve the right-recursive CST even for left-associative operators. */
static Status parse_binary_tail(ParserState *state, CstNode **out, const char *name,
                                bool (*accepts)(TokenType), ParseRule operand,
                                bool (*follows)(TokenType))
{
    CstNode *root = cst_create(name, parser_position(state));
    CstNode *tail = root;
    while (accepts(parser_peek(state)->type))
    {
        Status status = cst_expect(state, tail, parser_peek(state)->type, "expected operator");
        if (status == STATUS_OK)
        {
            status = parse_child(state, tail, operand);
        }
        if (status != STATUS_OK)
        {
            cst_destroy(root);
            return status;
        }
        CstNode *next = cst_create(name, parser_position(state));
        cst_add(tail, next);
        tail = next;
    }
    if (!follows(parser_peek(state)->type))
    {
        cst_destroy(root);
        return diagnostic_set(&state->diag, DIAG_SYNTAX, parser_position(state),
                              "unexpected token after operand");
    }
    *out = root;
    return STATUS_OK;
}

static Status parse_rest_factor(ParserState *state, CstNode **out)
{
    return parse_binary_tail(state, out, "RestFactor", multiplicative_operator, parse_factor,
                             follows_term);
}

Status parse_term(ParserState *state, CstNode **out)
{
    return parse_level(state, out, "Term", parse_factor, parse_rest_factor);
}

static Status parse_relation(ParserState *state, CstNode **out)
{
    return parse_level(state, out, "Relation", parse_term, parse_rest_term);
}

static Status parse_rest_relation(ParserState *state, CstNode **out)
{
    return parse_binary_tail(state, out, "RestRelation", relational_operator, parse_relation,
                             follows_logic);
}

static Status parse_logic(ParserState *state, CstNode **out)
{
    return parse_level(state, out, "Logic", parse_relation, parse_rest_relation);
}

static Status parse_rest_logic(ParserState *state, CstNode **out)
{
    return parse_binary_tail(state, out, "RestLogic", equality_operator, parse_logic,
                             follows_equality);
}

static Status parse_equality(ParserState *state, CstNode **out)
{
    return parse_level(state, out, "Equality", parse_logic, parse_rest_logic);
}

Status parse_expression_cst(ParserState *state, CstNode **out)
{
    return parse_level(state, out, "Expression", parse_equality, parse_assign_tail);
}

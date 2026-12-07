#include <stdio.h>
#include <string.h>
#include "parser.h"
#include "ast.h"
#include "lexer/token.h"
#include "lexer/error.h"

// Declared here in case lexer.h does not expose it
const char *tokenTypeToString(tokenType_t type);

typedef struct {
    const tokenList_t *list;
    int pos;
    int had_error;
    int panic; // suppresses cascading syntax errors until synchronization
} Parser;

static const token_t *peek_at(const Parser *p, int offset)
{
    int i = p->pos + offset;
    if (i >= p->list->count) i = p->list->count - 1;
    return &p->list->tokens[i];
}

static const token_t *peek(const Parser *p) { return peek_at(p, 0); }

static const token_t *previous(const Parser *p)
{
    return &p->list->tokens[p->pos > 0 ? p->pos - 1 : 0];
}

static int at_end(const Parser *p)
{
    return p->pos >= p->list->count || peek(p)->type == TOK_TYPE_EOF;
}

static const token_t *advance(Parser *p)
{
    if (!at_end(p)) p->pos++;
    return previous(p);
}

static int check(const Parser *p, tokenType_t t) { return peek(p)->type == t; }

static int match(Parser *p, tokenType_t t)
{
    if (!check(p, t)) return 0;
    advance(p);
    return 1;
}

static void syntax_error(Parser *p, const char *msg)
{
    if (p->panic) return;
    p->panic = 1;
    p->had_error = 1;

    const token_t *t = peek(p);
    char buf[256];
    snprintf(buf, sizeof(buf), "%s (nalezeno: %s)", msg, tokenTypeToString(t->type));
    errorReport(ERR_SYNTAX, t->line, buf);
}

static int expect(Parser *p, tokenType_t t, const char *msg)
{
    if (check(p, t)) { advance(p); return 1; }
    syntax_error(p, msg);
    return 0;
}

// Skips tokens after an error to reach a likely statement boundary
static void synchronize(Parser *p)
{
    p->panic = 0;
    while (!at_end(p)) {
        if (p->pos > 0 && previous(p)->type == TOK_TYPE_SEMICOLON) return;
        switch (peek(p)->type) {
            case TOK_TYPE_RBRACE: case TOK_TYPE_IF: case TOK_TYPE_WHILE:
            case TOK_TYPE_SKIP: case TOK_TYPE_STOP: case TOK_TYPE_PRINT:
            case TOK_TYPE_RETURN: case TOK_TYPE_LPAREN:
                return;
            default:
                advance(p);
        }
    }
}

static void list_append(ASTNode **head, ASTNode **tail, ASTNode *n)
{
    if (!n) return;
    if (!*head) *head = *tail = n;
    else { (*tail)->next = n; *tail = n; }
}

typedef ASTNode *(*ParseSubexprFn)(Parser *p);
typedef BinOp (*MapTokenBinOpFn)(tokenType_t tok);

static ASTNode *parse_expression(Parser *p);
static ASTNode *parse_unary(Parser *p);
static ASTNode *parse_primary(Parser *p);
static ASTNode *parse_statement(Parser *p);
static ASTNode *parse_block(Parser *p);

// Parses left-associative binary operators of a single precedence level
static ASTNode *parse_binary_left(Parser *p, ParseSubexprFn next_level,
                                  const tokenType_t *ops, int op_count,
                                  MapTokenBinOpFn map_op)
{
    ASTNode *left = next_level(p);
    while (left) {
        int matched = 0;
        for (int i = 0; i < op_count; i++) {
            if (check(p, ops[i])) {
                matched = 1;
                break;
            }
        }
        if (!matched) break;

        const token_t *op_tok = advance(p);
        ASTNode *right = next_level(p);
        if (!right) {
            ast_free(left);
            return NULL;
        }
        left = ast_create_binop(map_op(op_tok->type), left, right, op_tok->line);
    }
    return left;
}

static BinOp map_or(tokenType_t t) { (void)t; return BIN_OR; }
static BinOp map_and(tokenType_t t) { (void)t; return BIN_AND; }
static BinOp map_bit_or(tokenType_t t) { (void)t; return BIN_BIT_OR; }
static BinOp map_bit_and(tokenType_t t) { (void)t; return BIN_BIT_AND; }
static BinOp map_eq(tokenType_t t) { return t == TOK_TYPE_EQ ? BIN_EQ : BIN_NEQ; }

static BinOp map_cmp(tokenType_t t)
{
    switch (t) {
        case TOK_TYPE_LT:  return BIN_LT;
        case TOK_TYPE_GT:  return BIN_GT;
        case TOK_TYPE_LTE: return BIN_LTE;
        default:           return BIN_GTE;
    }
}

static BinOp map_term(tokenType_t t) { return t == TOK_TYPE_PLUS ? BIN_ADD : BIN_SUB; }

static BinOp map_factor(tokenType_t t)
{
    if (t == TOK_TYPE_DIVIDE) return BIN_DIV;
    if (t == TOK_TYPE_MODULO) return BIN_MOD;
    return BIN_MUL;
}

static ASTNode *parse_logic_or(Parser *p)
{
    ASTNode *left = parse_binary_left(p, parse_unary, NULL, 0, NULL);
    (void)left;
    static const tokenType_t ops[] = { TOK_TYPE_OR };
    ASTNode *(*next)(Parser *) = NULL;
    // Precedence chain: logic_or -> logic_and -> bit_or -> bit_and -> equality -> comparison -> term -> factor -> unary
    return parse_binary_left(p, (ParseSubexprFn)NULL, ops, 1, map_or);
}

// Keep explicit precedence functions so the hierarchy is easy to read
static ASTNode *parse_logic_and_chain(Parser *p);
static ASTNode *parse_bit_or_chain(Parser *p);
static ASTNode *parse_bit_and_chain(Parser *p);
static ASTNode *parse_equality_chain(Parser *p);
static ASTNode *parse_comparison_chain(Parser *p);
static ASTNode *parse_term_chain(Parser *p);
static ASTNode *parse_factor_chain(Parser *p);

static ASTNode *parse_logic_or_chain(Parser *p)
{
    static const tokenType_t ops[] = { TOK_TYPE_OR };
    return parse_binary_left(p, parse_logic_and_chain, ops, 1, map_or);
}

static ASTNode *parse_logic_and_chain(Parser *p)
{
    static const tokenType_t ops[] = { TOK_TYPE_AND };
    return parse_binary_left(p, parse_bit_or_chain, ops, 1, map_and);
}

// Bitwise operators sit between equality and logical && following C precedence
static ASTNode *parse_bit_or_chain(Parser *p)
{
    static const tokenType_t ops[] = { TOK_TYPE_BIT_OR };
    return parse_binary_left(p, parse_bit_and_chain, ops, 1, map_bit_or);
}

static ASTNode *parse_bit_and_chain(Parser *p)
{
    static const tokenType_t ops[] = { TOK_TYPE_BIT_AND };
    return parse_binary_left(p, parse_equality_chain, ops, 1, map_bit_and);
}

static ASTNode *parse_equality_chain(Parser *p)
{
    static const tokenType_t ops[] = { TOK_TYPE_EQ, TOK_TYPE_NEQ };
    return parse_binary_left(p, parse_comparison_chain, ops, 2, map_eq);
}

static ASTNode *parse_comparison_chain(Parser *p)
{
    static const tokenType_t ops[] = { TOK_TYPE_LT, TOK_TYPE_GT, TOK_TYPE_LTE, TOK_TYPE_GTE };
    return parse_binary_left(p, parse_term_chain, ops, 4, map_cmp);
}

static ASTNode *parse_term_chain(Parser *p)
{
    static const tokenType_t ops[] = { TOK_TYPE_PLUS, TOK_TYPE_MINUS };
    return parse_binary_left(p, parse_factor_chain, ops, 2, map_term);
}

static ASTNode *parse_factor_chain(Parser *p)
{
    static const tokenType_t ops[] = { TOK_TYPE_MULTIPLY, TOK_TYPE_DIVIDE, TOK_TYPE_MODULO };
    return parse_binary_left(p, parse_unary, ops, 3, map_factor);
}

static ASTNode *parse_expression(Parser *p)
{
    return parse_logic_or_chain(p);
}

static ASTNode *parse_unary(Parser *p)
{
    if (check(p, TOK_TYPE_NOT) || check(p, TOK_TYPE_MINUS)) {
        const token_t *op = advance(p);
        ASTNode *operand = parse_unary(p);
        if (!operand) return NULL;
        return ast_create_unop(op->type == TOK_TYPE_NOT ? UN_NOT : UN_NEG, operand, op->line);
    }
    return parse_primary(p);
}

// Parses a comma-separated argument list after '(' has already been consumed
static ASTNode *parse_call_args(Parser *p, int *ok)
{
    ASTNode *head = NULL, *tail = NULL;
    *ok = 1;
    if (!check(p, TOK_TYPE_RPAREN)) {
        do {
            ASTNode *arg = parse_expression(p);
            if (!arg) { ast_free(head); *ok = 0; return NULL; }
            list_append(&head, &tail, arg);
        } while (match(p, TOK_TYPE_COMMA));
    }
    if (!expect(p, TOK_TYPE_RPAREN, "ocekavana ')' za argumenty")) {
        ast_free(head);
        *ok = 0;
        return NULL;
    }
    return head;
}

static ASTNode *parse_primary(Parser *p)
{
    const token_t *t = peek(p);

    switch (t->type) {
        case TOK_TYPE_INT_LIT:
            advance(p);
            return ast_create_int(t->int_val, t->line);
        case TOK_TYPE_FLOAT_LIT:
            advance(p);
            return ast_create_float(t->float_val, t->line);
        case TOK_TYPE_CHAR_LIT:
            advance(p);
            return ast_create_char(t->int_val, t->line);
        case TOK_TYPE_STRING_LIT:
            advance(p);
            return ast_create_string(t->lexeme, t->line);
        case TOK_TYPE_TRUE:
            advance(p);
            return ast_create_bool(1, t->line);
        case TOK_TYPE_FALSE:
            advance(p);
            return ast_create_bool(0, t->line);

        case TOK_TYPE_IDENTIFIER: {
            advance(p);
            if (match(p, TOK_TYPE_LPAREN)) {
                int ok;
                ASTNode *args = parse_call_args(p, &ok);
                if (!ok) return NULL;
                return ast_create_call(t->lexeme, args, t->line);
            }
            return ast_create_var(t->lexeme, t->line);
        }

        case TOK_TYPE_LPAREN: {
            advance(p);
            ASTNode *inner = parse_expression(p);
            if (!inner) return NULL;
            if (!expect(p, TOK_TYPE_RPAREN, "ocekavana ')'")) { ast_free(inner); return NULL; }
            return inner;
        }

        default:
            syntax_error(p, "ocekavan vyraz");
            return NULL;
    }
}

static int token_to_datatype(tokenType_t t, DataType *out)
{
    switch (t) {
        case TOK_TYPE_INT:        *out = DT_INT;        return 1;
        case TOK_TYPE_UINT:       *out = DT_UINT;       return 1;
        case TOK_TYPE_INT_8:      *out = DT_INT8;       return 1;
        case TOK_TYPE_INT_16:     *out = DT_INT16;      return 1;
        case TOK_TYPE_INT_32:     *out = DT_INT32;      return 1;
        case TOK_TYPE_FLOAT:      *out = DT_FLOAT;      return 1;
        case TOK_TYPE_CHAR:       *out = DT_CHAR;       return 1;
        case TOK_TYPE_CHAR_ARRAY: *out = DT_CHAR_ARRAY; return 1;
        case TOK_TYPE_BOOL:       *out = DT_BOOL;       return 1;
        default:                  return 0;
    }
}

// Syntax: (type)name -> expr;
static ASTNode *parse_var_decl(Parser *p)
{
    int line = peek(p)->line;
    DataType type;

    advance(p);
    if (!token_to_datatype(peek(p)->type, &type)) {
        syntax_error(p, "ocekavan datovy typ (int, uint, int_8/16/32
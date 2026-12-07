#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *ast_strdup(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (!copy) {
        fprintf(stderr, "ast: out of memory\n");
        exit(1);
    }
    memcpy(copy, s, n);
    return copy;
}

static ASTNode *new_node(ASTNodeType type, int line)
{
    ASTNode *n = malloc(sizeof(ASTNode));
    if (!n) {
        fprintf(stderr, "ast: out of memory\n");
        exit(1);
    }
    memset(n, 0, sizeof(ASTNode));
    n->type = type;
    n->line = line;
    return n;
}

ASTNode *ast_create_var_decl(DataType type, const char *name, ASTNode *init, int line)
{
    ASTNode *n = new_node(NODE_VAR_DECL, line);
    n->as.var_decl.type = type;
    n->as.var_decl.name = ast_strdup(name);
    n->as.var_decl.init = init;
    return n;
}

ASTNode *ast_create_assign(const char *name, ASTNode *value, int line)
{
    ASTNode *n = new_node(NODE_ASSIGN, line);
    n->as.assign.name = ast_strdup(name);
    n->as.assign.value = value;
    return n;
}

ASTNode *ast_create_binop(BinOp op, ASTNode *left, ASTNode *right, int line)
{
    ASTNode *n = new_node(NODE_BINOP, line);
    n->as.binop.op = op;
    n->as.binop.left = left;
    n->as.binop.right = right;
    return n;
}

ASTNode *ast_create_unop(UnOp op, ASTNode *operand, int line)
{
    ASTNode *n = new_node(NODE_UNOP, line);
    n->as.unop.op = op;
    n->as.unop.operand = operand;
    return n;
}

ASTNode *ast_create_int(int value, int line)
{
    ASTNode *n = new_node(NODE_LITERAL, line);
    n->as.literal.kind = LIT_INT;
    n->as.literal.v.i = value;
    return n;
}

ASTNode *ast_create_float(double value, int line)
{
    ASTNode *n = new_node(NODE_LITERAL, line);
    n->as.literal.kind = LIT_FLOAT;
    n->as.literal.v.f = value;
    return n;
}

ASTNode *ast_create_char(int value, int line)
{
    ASTNode *n = new_node(NODE_LITERAL, line);
    n->as.literal.kind = LIT_CHAR;
    n->as.literal.v.i = value;
    return n;
}

ASTNode *ast_create_string(const char *value, int line)
{
    ASTNode *n = new_node(NODE_LITERAL, line);
    n->as.literal.kind = LIT_STRING;
    n->as.literal.v.s = ast_strdup(value);
    return n;
}

ASTNode *ast_create_bool(int value, int line)
{
    ASTNode *n = new_node(NODE_LITERAL, line);
    n->as.literal.kind = LIT_BOOL;
    n->as.literal.v.i = value ? 1 : 0;
    return n;
}

ASTNode *ast_create_var(const char *name, int line)
{
    ASTNode *n = new_node(NODE_VAR, line);
    n->as.var.name = ast_strdup(name);
    return n;
}

ASTNode *ast_create_if(ASTNode *cond, ASTNode *then_block, ASTNode *else_block, int line)
{
    ASTNode *n = new_node(NODE_IF, line);
    n->as.if_stmt.cond = cond;
    n->as.if_stmt.then_block = then_block;
    n->as.if_stmt.else_block = else_block;
    return n;
}

ASTNode *ast_create_while(ASTNode *cond, ASTNode *body, int line)
{
    ASTNode *n = new_node(NODE_WHILE, line);
    n->as.while_stmt.cond = cond;
    n->as.while_stmt.body = body;
    return n;
}

ASTNode *ast_create_skip(int line) { return new_node(NODE_SKIP, line); }
ASTNode *ast_create_stop(int line) { return new_node(NODE_STOP, line); }

ASTNode *ast_create_print(ASTNode *expr, int line)
{
    ASTNode *n = new_node(NODE_PRINT, line);
    n->as.print.expr = expr;
    return n;
}

ASTNode *ast_create_return(ASTNode *expr, int line)
{
    ASTNode *n = new_node(NODE_RETURN, line);
    n->as.ret.expr = expr;
    return n;
}

ASTNode *ast_create_block(ASTNode *stmts, int line)
{
    ASTNode *n = new_node(NODE_BLOCK, line);
    n->as.block.stmts = stmts;
    return n;
}

ASTNode *ast_create_call(const char *name, ASTNode *args, int line)
{
    ASTNode *n = new_node(NODE_CALL, line);
    n->as.call.name = ast_strdup(name);
    n->as.call.args = args;
    return n;
}

ASTNode *ast_create_func_def(const char *name, DataType ret_type, ASTNode *params, ASTNode *body, int line)
{
    ASTNode *n = new_node(NODE_FUNC_DEF, line);
    n->as.func_def.name = ast_strdup(name);
    n->as.func_def.ret_type = ret_type;
    n->as.func_def.params = params;
    n->as.func_def.body = body;
    return n;
}

static const char *dt_name(DataType t)
{
    switch (t) {
        case DT_INT:        return "int";
        case DT_UINT:       return "uint";
        case DT_INT8:       return "int_8";
        case DT_INT16:      return "int_16";
        case DT_INT32:      return "int_32";
        case DT_FLOAT:      return "float";
        case DT_CHAR:       return "char";
        case DT_CHAR_ARRAY: return "char[]";
        case DT_BOOL:       return "bool";
    }
    return "?";
}

static const char *binop_str(BinOp op)
{
    switch (op) {
        case BIN_ADD: return "+";   case BIN_SUB: return "-";
        case BIN_MUL: return "*";   case BIN_DIV: return "/";
        case BIN_MOD: return "%";   case BIN_EQ:  return "==";
        case BIN_NEQ: return "!=";  case BIN_LT:  return "<";
        case BIN_GT:  return ">";   case BIN_LTE: return "<=";
        case BIN_GTE: return ">=";  case BIN_AND: return "&&";
        case BIN_OR:  return "||";  case BIN_BIT_AND: return "&";
        case BIN_BIT_OR: return "|";
    }
    return "?";
}

static void pad(int indent)
{
    for (int i = 0; i < indent; i++) printf("  ");
}

// Prints a branch label and indents its subtree one level deeper
static void print_labeled(const char *label, ASTNode *child, int indent)
{
    pad(indent);
    printf("%s:\n", label);
    ast_print(child, indent + 1);
}

static void print_literal(const ASTNode *node)
{
    switch (node->as.literal.kind) {
        case LIT_INT:    printf("INT %d\n", node->as.literal.v.i); break;
        case LIT_FLOAT:  printf("FLOAT %g\n", node->as.literal.v.f); break;
        case LIT_CHAR:   printf("CHAR '%c'\n", node->as.literal.v.i); break;
        case LIT_STRING: printf("STRING \"%s\"\n", node->as.literal.v.s); break;
        case LIT_BOOL:   printf("BOOL %s\n", node->as.literal.v.i ? "true" : "false"); break;
    }
}

void ast_print(ASTNode *node, int indent)
{
    for (; node; node = node->next) {
        pad(indent);
        switch (node->type) {
            case NODE_VAR_DECL:
                printf("VAR_DECL (%s) %s\n", dt_name(node->as.var_decl.type), node->as.var_decl.name);
                ast_print(node->as.var_decl.init, indent + 1);
                break;
            case NODE_ASSIGN:
                printf("ASSIGN %s\n", node->as.assign.name);
                ast_print(node->as.assign.value, indent + 1);
                break;
            case NODE_BINOP:
                printf("BINOP %s\n", binop_str(node->as.binop.op));
                ast_print(node->as.binop.left, indent + 1);
                ast_print(node->as.binop.right, indent + 1);
                break;
            case NODE_UNOP:
                printf("UNOP %s\n", node->as.unop.op == UN_NEG ? "-" : "!");
                ast_print(node->as.unop.operand, indent + 1);
                break;
            case NODE_LITERAL:
                print_literal(node);
                break;
            case NODE_VAR:
                printf("VAR %s\n", node->as.var.name);
                break;
            case NODE_IF:
                printf("IF\n");
                print_labeled("cond", node->as.if_stmt.cond, indent + 1);
                print_labeled("then", node->as.if_stmt.then_block, indent + 1);
                if (node->as.if_stmt.else_block)
                    print_labeled("else", node->as.if_stmt.else_block, indent + 1);
                break;
            case NODE_WHILE:
                printf("WHILE\n");
                print_labeled("cond", node->as.while_stmt.cond, indent + 1);
                print_labeled("body", node->as.while_stmt.body, indent + 1);
                break;
            case NODE_SKIP:  printf("SKIP\n"); break;
            case NODE_STOP:  printf("STOP\n"); break;
            case NODE_PRINT:
                printf("PRINT\n");
                ast_print(node->as.print.expr, indent + 1);
                break;
            case NODE_RETURN:
                printf("RETURN\n");
                ast_print(node->as.ret.expr, indent + 1);
                break;
            case NODE_BLOCK:
                printf("BLOCK\n");
                ast_print(node->as.block.stmts, indent + 1);
                break;
            case NODE_CALL:
                printf("CALL %s\n", node->as.call.name);
                ast_print(node->as.call.args, indent + 1);
                break;
            case NODE_FUNC_DEF:
                printf("FUNC_DEF (%s) %s\n", dt_name(node->as.func_def.ret_type), node->as.func_def.name);
                print_labeled("params", node->as.func_def.params, indent + 1);
                print_labeled("body", node->as.func_def.body, indent + 1);
                break;
        }
    }
}

// Frees only the payload owned by a single node, leaving node->next to the caller
static void free_node_payload(ASTNode *node)
{
    switch (node->type) {
        case NODE_VAR_DECL:
            free(node->as.var_decl.name);
            ast_free(node->as.var_decl.init);
            break;
        case NODE_ASSIGN:
            free(node->as.assign.name);
            ast_free(node->as.assign.value);
            break;
        case NODE_BINOP:
            ast_free(node->as.binop.left);
            ast_free(node->as.binop.right);
            break;
        case NODE_UNOP:
            ast_free(node->as.unop.operand);
            break;
        case NODE_LITERAL:
            if (node->as.literal.kind == LIT_STRING) free(node->as.literal.v.s);
            break;
        case NODE_VAR:
            free(node->as.var.name);
            break;
        case NODE_IF:
            ast_free(node->as.if_stmt.cond);
            ast_free(node->as.if_stmt.then_block);
            ast_free(node->as.if_stmt.else_block);
            break;
        case NODE_WHILE:
            ast_free(node->as.while_stmt.cond);
            ast_free(node->as.while_stmt.body);
            break;
        case NODE_PRINT:
            ast_free(node->as.print.expr);
            break;
        case NODE_RETURN:
            ast_free(node->as.ret.expr);
            break;
        case NODE_BLOCK:
            ast_free(node->as.block.stmts);
            break;
        case NODE_CALL:
            free(node->as.call.name);
            ast_free(node->as.call.args);
            break;
        case NODE_FUNC_DEF:
            free(node->as.func_def.name);
            ast_free(node->as.func_def.params);
            ast_free(node->as.func_def.body);
            break;
        case NODE_SKIP:
        case NODE_STOP:
            break;
    }
}

void ast_free(ASTNode *node)
{
    while (node) {
        ASTNode *next = node->next;
        free_node_payload(node);
        free(node);
        node = next;
    }
}
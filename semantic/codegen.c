#include <stdlib.h>
#include "semantic/codegen.h"
#include "lexer/error.h"
#include "vm/bytecode.h"
#include "parser/ast.h"

typedef struct {
    int startIdx;
    int stopJumps[64]; // jump indices emitted by 'stop' statements inside this loop
    int stopCount;
} LoopContext;

static void genExpr(ASTNode *node, symTable_t *tab, Bytecode *bc);
static void genStmt(ASTNode *node, symTable_t *tab, Bytecode *bc, LoopContext *loop);

static void genLiteral(ASTNode *node, Bytecode *bc) {
    switch (node->as.literal.kind) {
        case LIT_INT:
            bytecode_emit_int(bc, OP_PUSH_INT, node->as.literal.v.i, node->line);
            break;
        case LIT_CHAR:
            bytecode_emit_int(bc, OP_PUSH_CHAR, node->as.literal.v.i, node->line);
            break;
        case LIT_BOOL:
            bytecode_emit_int(bc, OP_PUSH_BOOL, node->as.literal.v.i ? 1 : 0, node->line);
            break;
        case LIT_FLOAT:
            bytecode_emit_double(bc, node->as.literal.v.f, node->line);
            break;
        case LIT_STRING:
            bytecode_emit_str(bc, node->as.literal.v.s, node->line);
            break;
    }
}

static OpCode mapBinaryOp(BinOp op, int line) {
    switch (op) {
        case BIN_ADD:     return OP_ADD;
        case BIN_SUB:     return OP_SUB;
        case BIN_MUL:     return OP_MUL;
        case BIN_DIV:     return OP_DIV;
        case BIN_MOD:     return OP_MOD;
        case BIN_EQ:      return OP_EQ;
        case BIN_NEQ:     return OP_NEQ;
        case BIN_LT:      return OP_LT;
        case BIN_GT:      return OP_GT;
        case BIN_LTE:     return OP_LE;
        case BIN_GTE:     return OP_GE;
        case BIN_AND:     return OP_AND;
        case BIN_OR:      return OP_OR;
        case BIN_BIT_AND: return OP_BIT_AND;
        case BIN_BIT_OR:  return OP_BIT_OR;
        default:
            errorReport(ERR_SEMANTIC, line, "Neznamy binarni operator v codegen.");
            return OP_HALT;
    }
}

// Evaluates an expression and leaves one value on top of the VM stack
static void genExpr(ASTNode *node, symTable_t *tab, Bytecode *bc) {
    if (node == NULL) {
        errorReport(ERR_SEMANTIC, 0, "Prazdny vyraz v codegen.");
    }

    switch (node->type) {
        case NODE_LITERAL:
            genLiteral(node, bc);
            break;

        case NODE_VAR: {
            symbol_t *s = symtableFind(tab, node->as.var.name);
            if (s == NULL) {
                errorReport(ERR_SEMANTIC, node->line, "Chybejici symbol v codegen.");
            }
            bytecode_emit_int(bc, OP_LOAD, s->address, node->line);
            break;
        }

        case NODE_UNOP:
            genExpr(node->as.unop.operand, tab, bc);
            if (node->as.unop.op == UN_NEG) {
                bytecode_emit(bc, OP_NEG, node->line);
            } else if (node->as.unop.op == UN_NOT) {
                bytecode_emit(bc, OP_NOT, node->line);
            }
            break;

        case NODE_BINOP:
            genExpr(node->as.binop.left, tab, bc);
            genExpr(node->as.binop.right, tab, bc);
            bytecode_emit(bc, mapBinaryOp(node->as.binop.op, node->line), node->line);
            break;

        default:
            errorReport(ERR_SEMANTIC, node->line, "Neocekavany uzel ve vyrazu (codegen).");
    }
}

static void emitVarStore(const char *name, ASTNode *expr, int line, symTable_t *tab, Bytecode *bc) {
    genExpr(expr, tab, bc);
    symbol_t *s = symtableFind(tab, name);
    if (s == NULL) {
        errorReport(ERR_SEMANTIC, line, "Chybejici symbol v codegen.");
    }
    bytecode_emit_int(bc, OP_STORE, s->address, line);
}

// Patch placeholder jump targets once branch offsets are known
static void genIfStmt(ASTNode *node, symTable_t *tab, Bytecode *bc, LoopContext *loop) {
    genExpr(node->as.if_stmt.cond, tab, bc);
    int jmpFalseIdx = bytecode_emit_int(bc, OP_JMP_FALSE, 0, node->line);

    genStmt(node->as.if_stmt.then_block, tab, bc, loop);

    if (node->as.if_stmt.else_block != NULL) {
        int jmpEndIdx = bytecode_emit_int(bc, OP_JMP, 0, node->line);
        bytecode_patch(bc, jmpFalseIdx, bytecode_next(bc));

        genStmt(node->as.if_stmt.else_block, tab, bc, loop);
        bytecode_patch(bc, jmpEndIdx, bytecode_next(bc));
    } else {
        bytecode_patch(bc, jmpFalseIdx, bytecode_next(bc));
    }
}

static void genWhileStmt(ASTNode *node, symTable_t *tab, Bytecode *bc) {
    int loopStart = bytecode_next(bc);

    genExpr(node->as.while_stmt.cond, tab, bc);
    int exitJmpIdx = bytecode_emit_int(bc, OP_JMP_FALSE, 0, node->line);

    LoopContext currentLoop = {
        .startIdx = loopStart,
        .stopCount = 0
    };

    genStmt(node->as.while_stmt.body, tab, bc, &currentLoop);
    bytecode_emit_int(bc, OP_JMP, loopStart, node->line);

    int loopEnd = bytecode_next(bc);
    bytecode_patch(bc, exitJmpIdx, loopEnd);

    for (int i = 0; i < currentLoop.stopCount; i++) {
        bytecode_patch(bc, currentLoop.stopJumps[i], loopEnd);
    }
}

static void genStmt(ASTNode *node, symTable_t *tab, Bytecode *bc, LoopContext *loop) {
    for (; node != NULL; node = node->next) {
        switch (node->type) {
            case NODE_BLOCK:
                genStmt(node->as.block.stmts, tab, bc, loop);
                break;

            case NODE_VAR_DECL:
                emitVarStore(node->as.var_decl.name, node->as.var_decl.init, node->line, tab, bc);
                break;

            case NODE_ASSIGN:
                emitVarStore(node->as.assign.name, node->as.assign.value, node->line, tab, bc);
                break;

            case NODE_PRINT:
                genExpr(node->as.print.expr, tab, bc);
                bytecode_emit(bc, OP_PRINT, node->line);
                break;

            case NODE_RETURN:
                if (node->as.ret.expr != NULL) {
                    genExpr(node->as.ret.expr, tab, bc);
                }
                bytecode_emit(bc, OP_HALT, node->line);
                break;

            case NODE_IF:
                genIfStmt(node, tab, bc, loop);
                break;

            case NODE_WHILE:
                genWhileStmt(node, tab, bc);
                break;

            case NODE_SKIP:
                if (loop == NULL) {
                    errorReport(ERR_SEMANTIC, node->line, "Skip mimo loop");
                }
                bytecode_emit_int(bc, OP_JMP, loop->startIdx, node->line);
                break;

            case NODE_STOP: {
                if (loop == NULL) {
                    errorReport(ERR_SEMANTIC, node->line, "Stop mimo loop");
                }
                int stopIdx = bytecode_emit_int(bc, OP_JMP, 0, node->line);
                if (loop->stopCount < 64) {
                    loop->stopJumps[loop->stopCount++] = stopIdx;
                } else {
                    errorReport(ERR_SEMANTIC, node->line, "Prekrocen limit 64 'stop' prikazu v jednom cyklu.");
                }
                break;
            }

            default:
                errorReport(ERR_SEMANTIC, node->line, "Neocekavany prikaz v codegen.");
        }
    }
}

Bytecode* codegenGenerate(ASTNode *root, symTable_t *tab) {
    Bytecode *bc = bytecode_create();
    if (bc == NULL) {
        errorReport(ERR_SEMANTIC, 0, "Chyba alokace bytecode.");
    }

    genStmt(root, tab, bc, NULL);
    bytecode_emit(bc, OP_HALT, 0);
    return bc;
}
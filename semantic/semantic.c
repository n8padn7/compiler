#include <stdio.h>
#include <string.h>
#include "semantic/semantic.h"
#include "parser/ast.h"
#include "semantic/symtable.h"
#include "lexer/error.h"

static DataType checkExpr(ASTNode *node, symTable_t *tab);
static void checkStmt(ASTNode *node, symTable_t *tab, int inLoop);

static int isIntType(DataType type) {
    return type == DT_INT || type == DT_UINT ||
           type == DT_INT8 || type == DT_INT16 || type == DT_INT32;
}

static int isNumericType(DataType type) {
    return type == DT_FLOAT || isIntType(type);
}

// Allows exact matches, integer-to-integer conversions, and widening int/char to float
static int typesCompatible(DataType target, DataType value) {
    if (target == value) {
        return 1;
    }
    if (isIntType(target) && isIntType(value)) {
        return 1;
    }
    if (target == DT_FLOAT && isIntType(value)) {
        return 1;
    }
    return 0;
}

static DataType literalToDataType(LitKind kind) {
    switch (kind) {
        case LIT_INT:    return DT_INT;
        case LIT_FLOAT:  return DT_FLOAT;
        case LIT_CHAR:   return DT_CHAR;
        case LIT_STRING: return DT_CHAR_ARRAY;
        case LIT_BOOL:   return DT_BOOL;
    }
    return DT_INT;
}

static DataType checkUnaryExpr(ASTNode *node, symTable_t *tab) {
    DataType t = checkExpr(node->as.unop.operand, tab);
    if (node->as.unop.op == UN_NEG) {
        if (isNumericType(t)) {
            return t;
        }
        errorReport(ERR_SEMANTIC, node->line, "Pouziti minus pred neciselnou promennou.");
    } else if (node->as.unop.op == UN_NOT) {
        if (t == DT_BOOL) {
            return DT_BOOL;
        }
        errorReport(ERR_SEMANTIC, node->line, "Negace pouzita ne na bool.");
    }
    return DT_INT;
}

static DataType checkBinaryExpr(ASTNode *node, symTable_t *tab) {
    DataType left = checkExpr(node->as.binop.left, tab);
    DataType right = checkExpr(node->as.binop.right, tab);

    switch (node->as.binop.op) {
        case BIN_ADD:
        case BIN_SUB:
        case BIN_MUL:
        case BIN_DIV:
            if (!isNumericType(left) || !isNumericType(right)) {
                errorReport(ERR_SEMANTIC, node->line, "Aritmeticka operace vyzaduje cisla.");
            }
            return (left == DT_FLOAT || right == DT_FLOAT) ? DT_FLOAT : DT_INT;

        case BIN_MOD:
        case BIN_BIT_AND:
        case BIN_BIT_OR:
            if (!isIntType(left) || !isIntType(right)) {
                errorReport(ERR_SEMANTIC, node->line, "Operace %, & a | vyzaduje cela cisla.");
            }
            return DT_INT;

        case BIN_LT:
        case BIN_GT:
        case BIN_LTE:
        case BIN_GTE:
            if (!isNumericType(left) || !isNumericType(right)) {
                errorReport(ERR_SEMANTIC, node->line, "Operace < <= > >= vyzaduje cisla.");
            }
            return DT_BOOL;

        case BIN_EQ:
        case BIN_NEQ:
            if ((!isNumericType(left) || !isNumericType(right)) && (left != right)) {
                errorReport(ERR_SEMANTIC, node->line, "Operace == a != vyzaduje cisla ci stejne typy");
            }
            return DT_BOOL;

        case BIN_AND:
        case BIN_OR:
            if (left != DT_BOOL || right != DT_BOOL) {
                errorReport(ERR_SEMANTIC, node->line, "Oba cleni operace musi byt bool");
            }
            return DT_BOOL;

        default:
            errorReport(ERR_SEMANTIC, node->line, "Neznamy binarni operator.");
            return DT_INT;
    }
}

static DataType checkExpr(ASTNode *node, symTable_t *tab) {
    if (node == NULL) {
        errorReport(ERR_SEMANTIC, 0, "Prazdny vyraz.");
    }

    switch (node->type) {
        case NODE_LITERAL:
            return literalToDataType(node->as.literal.kind);

        case NODE_VAR: {
            symbol_t *s = symtableFind(tab, node->as.var.name);
            if (s == NULL) {
                char msg[128];
                snprintf(msg, sizeof(msg), "Pouziti nedeklarovane promenne '%s'.", node->as.var.name);
                errorReport(ERR_SEMANTIC, node->line, msg);
            }
            return s->type;
        }

        case NODE_UNOP:
            return checkUnaryExpr(node, tab);

        case NODE_BINOP:
            return checkBinaryExpr(node, tab);

        default:
            errorReport(ERR_SEMANTIC, node->line, "Neocekavany uzel ve vyrazu.");
            return DT_INT;
    }
}

static void checkVarDeclStmt(ASTNode *node, symTable_t *tab) {
    DataType initType = checkExpr(node->as.var_decl.init, tab);
    if (!typesCompatible(node->as.var_decl.type, initType)) {
        errorReport(ERR_SEMANTIC, node->line, "Nekompatibilni typ pri deklaraci promenne.");
    }
    if (symtableAdd(tab, node->as.var_decl.name, node->as.var_decl.type) == -1) {
        errorReport(ERR_SEMANTIC, node->line, "Promenna s timto nazvem uz byla deklarovana.");
    }
}

static void checkAssignStmt(ASTNode *node, symTable_t *tab) {
    symbol_t *s = symtableFind(tab, node->as.assign.name);
    if (s == NULL) {
        errorReport(ERR_SEMANTIC, node->line, "Prirazeni do nedeklarovane promenne.");
    }
    DataType valType = checkExpr(node->as.assign.value, tab);
    if (!typesCompatible(s->type, valType)) {
        errorReport(ERR_SEMANTIC, node->line, "Nekompatibilni typ pri prirazeni.");
    }
}

// Tracks loop nesting depth via inLoop so 'skip' and 'stop' are rejected outside loops
static void checkStmt(ASTNode *node, symTable_t *tab, int inLoop) {
    for (; node != NULL; node = node->next) {
        switch (node->type) {
            case NODE_BLOCK:
                checkStmt(node->as.block.stmts, tab, inLoop);
                break;

            case NODE_VAR_DECL:
                checkVarDeclStmt(node, tab);
                break;

            case NODE_ASSIGN:
                checkAssignStmt(node, tab);
                break;

            case NODE_IF:
                if (checkExpr(node->as.if_stmt.cond, tab) != DT_BOOL) {
                    errorReport(ERR_SEMANTIC, node->line, "Podminka v 'if' musi byt typu bool.");
                }
                checkStmt(node->as.if_stmt.then_block, tab, inLoop);
                if (node->as.if_stmt.else_block != NULL) {
                    checkStmt(node->as.if_stmt.else_block, tab, inLoop);
                }
                break;

            case NODE_WHILE:
                if (checkExpr(node->as.while_stmt.cond, tab) != DT_BOOL) {
                    errorReport(ERR_SEMANTIC, node->line, "Podminka v 'while' musi byt typu bool.");
                }
                checkStmt(node->as.while_stmt.body, tab, inLoop + 1);
                break;

            case NODE_SKIP:
            case NODE_STOP:
                if (inLoop == 0) {
                    errorReport(ERR_SEMANTIC, node->line, "Prikaz 'skip' nebo 'stop' lze pouzit jen uvnitr cyklu while.");
                }
                break;

            case NODE_PRINT:
                checkExpr(node->as.print.expr, tab);
                break;

            case NODE_RETURN:
                if (node->as.ret.expr != NULL) {
                    checkExpr(node->as.ret.expr, tab);
                }
                break;

            default:
                errorReport(ERR_SEMANTIC, node->line, "Neocekavany typ prikazu v AST.");
        }
    }
}

void semanticAnalyze(ASTNode *root, symTable_t *tab) {
    checkStmt(root, tab, 0);
}
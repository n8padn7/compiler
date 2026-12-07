//
// Created by kovarik on 12/7/26.
//

#ifndef COMPILER_AST_H
#define COMPILER_AST_H

typedef enum {
    DT_INT,
    DT_UINT,
    DT_INT8,
    DT_INT16,
    DT_INT32,
    DT_FLOAT,
    DT_CHAR,
    DT_CHAR_ARRAY,      // string type in language syntax
    DT_BOOL
} DataType;

typedef enum {
    BIN_ADD, BIN_SUB, BIN_MUL, BIN_DIV, BIN_MOD,
    BIN_EQ, BIN_NEQ, BIN_LT, BIN_GT, BIN_LTE, BIN_GTE,
    BIN_AND, BIN_OR, BIN_BIT_AND, BIN_BIT_OR
} BinOp;

typedef enum {
    UN_NEG,
    UN_NOT
} UnOp;

typedef enum {
    LIT_INT,
    LIT_FLOAT,
    LIT_CHAR,
    LIT_STRING,
    LIT_BOOL
} LitKind;

// Syntax forms covered by AST nodes:
// var decl: (type)name -> expr;   assign: name -> expr;
// if : cond : { } else { }       while : cond : { }
// skip; (continue)               stop; (break)
typedef enum {
    NODE_VAR_DECL,
    NODE_ASSIGN,
    NODE_BINOP,
    NODE_UNOP,
    NODE_LITERAL,
    NODE_VAR,
    NODE_IF,
    NODE_WHILE,
    NODE_SKIP,
    NODE_STOP,
    NODE_PRINT,
    NODE_RETURN,
    NODE_BLOCK,
    NODE_FUNC_DEF,
    NODE_CALL
} ASTNodeType;

typedef struct ASTNode ASTNode;

struct ASTNode {
    ASTNodeType type;
    int line;               // source line used for semantic and VM diagnostics
    ASTNode *next;          // sibling node in a statement list, parameter list, or argument list

    union {
        struct { DataType type; char *name; ASTNode *init; }          var_decl;
        struct { char *name; ASTNode *value; }                        assign;
        struct { BinOp op; ASTNode *left; ASTNode *right; }           binop;
        struct { UnOp op; ASTNode *operand; }                         unop;
        struct {
            LitKind kind;
            union { int i; double f; char *s; } v;                    // LIT_CHAR and LIT_BOOL store values in v.i
        } literal;
        struct { char *name; }                                        var;
        struct { ASTNode *cond; ASTNode *then_block; ASTNode *else_block; } if_stmt;
        struct { ASTNode *cond; ASTNode *body; }                      while_stmt;
        struct { ASTNode *expr; }                                     print;
        struct { ASTNode *expr; }                                     ret;   // optional return expression (may be NULL)
        struct { ASTNode *stmts; }                                    block;
        struct { char *name; ASTNode *args; }                         call;
        struct { char *name; DataType ret_type; ASTNode *params; ASTNode *body; } func_def;
    } as;
};

// Constructors copy strings and transfer child node ownership to the parent node
ASTNode *ast_create_var_decl(DataType type, const char *name, ASTNode *init, int line);
ASTNode *ast_create_assign(const char *name, ASTNode *value, int line);
ASTNode *ast_create_binop(BinOp op, ASTNode *left, ASTNode *right, int line);
ASTNode *ast_create_unop(UnOp op, ASTNode *operand, int line);
ASTNode *ast_create_int(int value, int line);
ASTNode *ast_create_float(double value, int line);
ASTNode *ast_create_char(int value, int line);
ASTNode *ast_create_string(const char *value, int line);
ASTNode *ast_create_bool(int value, int line);
ASTNode *ast_create_var(const char *name, int line);
ASTNode *ast_create_if(ASTNode *cond, ASTNode *then_block, ASTNode *else_block, int line);
ASTNode *ast_create_while(ASTNode *cond, ASTNode *body, int line);
ASTNode *ast_create_skip(int line);
ASTNode *ast_create_stop(int line);
ASTNode *ast_create_print(ASTNode *expr, int line);
ASTNode *ast_create_return(ASTNode *expr, int line);
ASTNode *ast_create_block(ASTNode *stmts, int line);
ASTNode *ast_create_call(const char *name, ASTNode *args, int line);
ASTNode *ast_create_func_def(const char *name, DataType ret_type, ASTNode *params, ASTNode *body, int line);

char *ast_strdup(const char *s);

// Prints the node, its children, and any following siblings via ->next
void ast_print(ASTNode *node, int indent);

// Recursively frees a node, its children, and all subsequent ->next siblings
void ast_free(ASTNode *node);

#endif


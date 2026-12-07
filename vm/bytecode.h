#ifndef COMPILER_BYTECODE_H
#define COMPILER_BYTECODE_H
#ifndef BYTECODE_H
#define BYTECODE_H

#include <stdio.h>

typedef enum {
    // Push constants onto the stack
    OP_PUSH_INT,
    OP_PUSH_FLOAT,
    OP_PUSH_STR,
    OP_PUSH_CHAR,
    OP_PUSH_BOOL,
    OP_POP,

    // Variable slots (operand is slot address)
    OP_LOAD,
    OP_STORE,

    // Binary ops pop b then a (with a below b) and push (a OP b)
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_MOD,
    OP_NEG,

    // Comparisons push boolean results
    OP_EQ,
    OP_NEQ,
    OP_LT,
    OP_GT,
    OP_LE,
    OP_GE,

    OP_AND,
    OP_OR,
    OP_NOT,

    OP_BIT_AND,
    OP_BIT_OR,

    OP_TO_INT,
    OP_TO_FLOAT,

    // Control flow jumps
    OP_JMP,
    OP_JMP_FALSE,
    OP_JMP_TRUE,

    OP_PRINT,
    OP_HALT,

    OP_COUNT // sentinel count of opcodes, not an instruction
} OpCode;

// Operand type used during bytecode serialization and deserialization
typedef enum {
    OPERAND_NONE,
    OPERAND_INT,
    OPERAND_DOUBLE,
    OPERAND_STR
} OperandKind;

typedef struct {
    OpCode opcode;
    long long arg_int;
    double arg_double;
    char *arg_str; // owned copy, freed in bytecode_free
    int line;      // source line for diagnostics, or 0 if unavailable
} Instruction;

// Dynamic array of bytecode instructions
typedef struct {
    Instruction *instructions;
    int count;
    int capacity;
} Bytecode;

const char *opcode_name(OpCode op);
OperandKind opcode_operand(OpCode op);

// Case-insensitive opcode lookup; returns -1 if unknown
int opcode_from_name(const char *name);

Bytecode *bytecode_create(void);
void bytecode_free(Bytecode *bc);

int bytecode_emit(Bytecode *bc, OpCode op, int line);
int bytecode_emit_int(Bytecode *bc, OpCode op, long long value, int line);
int bytecode_emit_double(Bytecode *bc, double value, int line);

// Copies text so the caller can free or reuse the original buffer
int bytecode_emit_str(Bytecode *bc, const char *text, int line);

// Returns the index where the next instruction will be emitted
int bytecode_next(const Bytecode *bc);

// Backpatches a jump target after branch offsets are known (e.g. if/else, while)
void bytecode_patch(Bytecode *bc, int index, int target);

// Checks jump targets and required operands before running the VM; returns 1 if valid
int bytecode_validate(const Bytecode *bc);

// Text IR format (one instruction per line, '#' comments allowed):
//   0004: ADD
//   0005: STORE 0 @12   (@12 is optional source line info)
void bytecode_fprint(const Bytecode *bc, FILE *out);
void bytecode_print(const Bytecode *bc);
int bytecode_save_to_file(const Bytecode *bc, const char *filename);
Bytecode *bytecode_load_from_file(const char *filename);

// CamelCase aliases kept for compatibility with earlier code
#define bytecodeCreate        bytecode_create
#define bytecodeFree          bytecode_free
#define bytecodeEmit          bytecode_emit
#define bytecodeEmitInt       bytecode_emit_int
#define bytecodeEmitDouble    bytecode_emit_double
#define bytecodeEmitStr       bytecode_emit_str
#define bytecodeNext          bytecode_next
#define bytecodePatch         bytecode_patch
#define bytecodePrint         bytecode_print
#define bytecodeSaveToFile    bytecode_save_to_file
#define bytecodeLoadFromFile  bytecode_load_from_file

#endif // BYTECODE_H
#endif //COMPILER_BYTECODE_H

#ifndef VM_H
#define VM_H

#include <stdio.h>
#include "bytecode.h"

#define VM_STACK_SIZE 1024
#define VM_VARIABLES_SIZE 256
#define VM_MAX_STEPS 10000000LL // guards against infinite loops during execution

#define VM_OK 0
#define VM_ERROR 1

typedef enum {
    VAL_NONE,
    VAL_INT,
    VAL_FLOAT,
    VAL_BOOL,
    VAL_CHAR,
    VAL_STRING
} ValueType;

// Tagged value; VAL_BOOL and VAL_CHAR use field i
typedef struct {
    ValueType type;
    long long i;
    double f;
    const char *s; // non-owning pointer; string lifetime is managed elsewhere
} Value;

typedef struct {
    Value stack[VM_STACK_SIZE];
    int sp; // stack pointer: number of values currently on stack
    Value variables[VM_VARIABLES_SIZE];
    int ip; // instruction pointer (index into bytecode instructions)
    long long steps;
    int error; // non-zero stops execution and signals an error
    char **temp_strings; // heap strings created at runtime (e.g. concatenation), freed at end
    int temp_count;
    int temp_capacity;
} VM;

// Runs bytecode to stdout and prints a header before program output so test scripts
// can separate VM output from earlier debug dumps in main.c; errors go to stderr.
int vm_run(const Bytecode *bc);

// Runs bytecode with a custom output stream and step limit (<= 0 means unlimited).
// Intended for VM unit tests without the default banner.
int vm_run_ex(const Bytecode *bc, FILE *out, long long max_steps);

#define vmRun vm_run

#endif


#include "vm.h"
#include <limits.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static Value make_int(long long x) {
    Value v;
    v.type = VAL_INT;
    v.i = x;
    v.f = 0.0;
    v.s = NULL;
    return v;
}

static Value make_float(double x) {
    Value v = make_int(0);
    v.type = VAL_FLOAT;
    v.f = x;
    return v;
}

static Value make_bool(int x) {
    Value v = make_int(x != 0);
    v.type = VAL_BOOL;
    return v;
}

static Value make_char(long long x) {
    Value v = make_int(x);
    v.type = VAL_CHAR;
    return v;
}

static Value make_string(const char *s) {
    Value v = make_int(0);
    v.type = VAL_STRING;
    v.s = s;
    return v;
}

static Value make_none(void) {
    Value v = make_int(0);
    v.type = VAL_NONE;
    return v;
}

static int is_integer(Value v) {
    return v.type == VAL_INT || v.type == VAL_CHAR;
}

static int is_number(Value v) {
    return is_integer(v) || v.type == VAL_FLOAT;
}

static double to_double(Value v) {
    if (v.type == VAL_FLOAT) {
        return v.f;
    }
    return (double)v.i;
}

static const char *type_name(Value v) {
    switch (v.type) {
        case VAL_INT:    return "int";
        case VAL_FLOAT:  return "float";
        case VAL_BOOL:   return "bool";
        case VAL_CHAR:   return "char";
        case VAL_STRING: return "string";
        default:         return "none";
    }
}

// Formats a value into a text buffer for printing or string concatenation
static void value_to_text(Value v, char *buf, size_t size) {
    switch (v.type) {
        case VAL_INT:
            sprintf(buf, "%lld", v.i);
            break;
        case VAL_FLOAT:
            sprintf(buf, "%g", v.f);
            break;
        case VAL_BOOL:
            strcpy(buf, v.i ? "true" : "false");
            break;
        case VAL_CHAR:
            buf[0] = (char)v.i;
            buf[1] = '\0';
            break;
        case VAL_STRING:
            strncpy(buf, v.s, size - 1);
            buf[size - 1] = '\0';
            break;
        default:
            strcpy(buf, "none");
            break;
    }
}

// Evaluates bool or integer values as truthy/falsy; returns 1 on valid type
static int is_true(Value v, int *result) {
    if (v.type == VAL_BOOL || v.type == VAL_INT) {
        *result = (v.i != 0);
        return 1;
    }
    return 0;
}

// Reports only the first runtime error and stops the VM execution loop
static void vm_error(VM *vm, int line, const char *format, ...) {
    va_list args;

    if (vm->error) {
        return;
    }
    vm->error = 1;
    fflush(stdout);

    if (line > 0) {
        fprintf(stderr, "Runtime error at line %d: ", line);
    } else {
        fprintf(stderr, "Runtime error: ");
    }
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fprintf(stderr, "\n");
}

static void vm_push(VM *vm, Value v, int line) {
    if (vm->sp >= VM_STACK_SIZE) {
        vm_error(vm, line, "stack overflow");
        return;
    }
    vm->stack[vm->sp] = v;
    vm->sp++;
}

static Value vm_pop(VM *vm, int line) {
    if (vm->sp <= 0) {
        vm_error(vm, line, "stack underflow");
        return make_none();
    }
    vm->sp--;
    return vm->stack[vm->sp];
}

// Tracks heap strings created at runtime so they can be freed when the VM exits
static int vm_remember_string(VM *vm, char *s) {
    if (vm->temp_count == vm->temp_capacity) {
        int new_capacity = (vm->temp_capacity == 0) ? 16 : vm->temp_capacity * 2;
        char **tmp = (char **)realloc(vm->temp_strings, (size_t)new_capacity * sizeof(char *));
        if (tmp == NULL) {
            return 0;
        }
        vm->temp_strings = tmp;
        vm->temp_capacity = new_capacity;
    }
    vm->temp_strings[vm->temp_count] = s;
    vm->temp_count++;
    return 1;
}

// Uses integer arithmetic when both operands are integers, otherwise promotes to double
static const char *calculate(OpCode op, Value a, Value b, Value *res) {
    if (!is_number(a) || !is_number(b)) {
        return "arithmetic operands must be numbers";
    }

    if (is_integer(a) && is_integer(b)) {
        long long x = a.i;
        long long y = b.i;

        if (op == OP_ADD) {
            *res = make_int(x + y);
        } else if (op == OP_SUB) {
            *res = make_int(x - y);
        } else if (op == OP_MUL) {
            *res = make_int(x * y);
        } else if (op == OP_DIV) {
            if (y == 0) {
                return "division by zero";
            }
            if (x == LLONG_MIN && y == -1) {
                return "integer overflow";
            }
            *res = make_int(x / y);
        } else {
            if (y == 0) {
                return "modulo by zero";
            }
            if (y == -1) {
                *res = make_int(0);
            } else {
                *res = make_int(x % y);
            }
        }
        return NULL;
    }

    double x = to_double(a);
    double y = to_double(b);

    if (op == OP_ADD) {
        *res = make_float(x + y);
    } else if (op == OP_SUB) {
        *res = make_float(x - y);
    } else if (op == OP_MUL) {
        *res = make_float(x * y);
    } else if (op == OP_DIV) {
        if (y == 0.0) {
            return "division by zero";
        }
        *res = make_float(x / y);
    } else {
        if (y == 0.0) {
            return "modulo by zero";
        }
        *res = make_float(x - (double)(long long)(x / y) * y);
    }
    return NULL;
}

static const char *compare(OpCode op, Value a, Value b, Value *res) {
    int cmp = 0;
    int r = 0;

    if (is_integer(a) && is_integer(b)) {
        cmp = (a.i > b.i) - (a.i < b.i);
    } else if (is_number(a) && is_number(b)) {
        double x = to_double(a);
        double y = to_double(b);
        cmp = (x > y) - (x < y);
    } else if (a.type == VAL_STRING && b.type == VAL_STRING) {
        cmp = strcmp(a.s, b.s);
    } else if (a.type == VAL_BOOL && b.type == VAL_BOOL && (op == OP_EQ || op == OP_NEQ)) {
        cmp = (a.i != b.i);
    } else {
        return "cannot compare these types";
    }

    if (op == OP_EQ)      r = (cmp == 0);
    else if (op == OP_NEQ) r = (cmp != 0);
    else if (op == OP_LT)  r = (cmp < 0);
    else if (op == OP_GT)  r = (cmp > 0);
    else if (op == OP_LE)  r = (cmp <= 0);
    else if (op == OP_GE)  r = (cmp >= 0);

    *res = make_bool(r);
    return NULL;
}

static void exec_add(VM *vm, int line) {
    Value b = vm_pop(vm, line);
    Value a = vm_pop(vm, line);
    if (vm->error) {
        return;
    }

    if (a.type == VAL_STRING && b.type == VAL_STRING) {
        size_t la = strlen(a.s);
        size_t lb = strlen(b.s);
        char *joined = (char *)malloc(la + lb + 1);
        if (joined == NULL || !vm_remember_string(vm, joined)) {
            free(joined);
            vm_error(vm, line, "out of memory");
            return;
        }
        memcpy(joined, a.s, la);
        memcpy(joined + la, b.s, lb + 1);
        vm_push(vm, make_string(joined), line);
        return;
    }

    if (a.type == VAL_STRING || b.type == VAL_STRING) {
        vm_error(vm, line, "cannot add %s and %s", type_name(a), type_name(b));
        return;
    }

    Value r;
    const char *err = calculate(OP_ADD, a, b, &r);
    if (err != NULL) {
        vm_error(vm, line, "%s", err);
    } else {
        vm_push(vm, r, line);
    }
}

static void exec_binary_math(VM *vm, OpCode op, int line) {
    Value b = vm_pop(vm, line);
    Value a = vm_pop(vm, line);
    if (vm->error) {
        return;
    }

    Value r;
    const char *err = calculate(op, a, b, &r);
    if (err != NULL) {
        vm_error(vm, line, "%s", err);
    } else {
        vm_push(vm, r, line);
    }
}

static void exec_compare(VM *vm, OpCode op, int line) {
    Value b = vm_pop(vm, line);
    Value a = vm_pop(vm, line);
    if (vm->error) {
        return;
    }

    Value r;
    const char *err = compare(op, a, b, &r);
    if (err != NULL) {
        vm_error(vm, line, "%s (%s and %s)", err, type_name(a), type_name(b));
    } else {
        vm_push(vm, r, line);
    }
}

static void exec_logic_binary(VM *vm, OpCode op, int line) {
    Value b = vm_pop(vm, line);
    Value a = vm_pop(vm, line);
    if (vm->error) {
        return;
    }

    int x, y;
    if (!is_true(a, &x) || !is_true(b, &y)) {
        vm_error(vm, line, "logical operands must be bool");
        return;
    }
    vm_push(vm, make_bool(op == OP_AND ? (x && y) : (x || y)), line);
}

static void exec_bitwise(VM *vm, OpCode op, int line) {
    Value b = vm_pop(vm, line);
    Value a = vm_pop(vm, line);
    if (vm->error) {
        return;
    }

    if (!is_integer(a) || !is_integer(b)) {
        vm_error(vm, line, "bitwise operands must be integers");
        return;
    }
    vm_push(vm, make_int(op == OP_BIT_AND ? (a.i & b.i) : (a.i | b.i)), line);
}

static void exec_to_int(VM *vm, int line) {
    Value a = vm_pop(vm, line);
    if (vm->error) {
        return;
    }

    if (a.type == VAL_FLOAT) {
        // Reject NaN and values outside signed 64-bit range
        if (a.f != a.f || a.f >= 9.2e18 || a.f <= -9.2e18) {
            vm_error(vm, line, "float value is out of int range");
        } else {
            vm_push(vm, make_int((long long)a.f), line);
        }
    } else if (is_integer(a) || a.type == VAL_BOOL) {
        vm_push(vm, make_int(a.i), line);
    } else {
        vm_error(vm, line, "cannot convert %s to int", type_name(a));
    }
}

static void exec_to_float(VM *vm, int line) {
    Value a = vm_pop(vm, line);
    if (vm->error) {
        return;
    }

    if (a.type == VAL_FLOAT) {
        vm_push(vm, a, line);
    } else if (is_integer(a) || a.type == VAL_BOOL) {
        vm_push(vm, make_float((double)a.i), line);
    } else {
        vm_error(vm, line, "cannot convert %s to float", type_name(a));
    }
}

static void exec_print(VM *vm, FILE *out, int line) {
    Value a = vm_pop(vm, line);
    if (vm->error) {
        return;
    }

    if (a.type == VAL_STRING) {
        fputs(a.s, out);
    } else {
        char buffer[64];
        value_to_text(a, buffer, sizeof(buffer));
        fputs(buffer, out);
    }
    fputc('\n', out);
}

int vm_run(const Bytecode *bc) {
    printf("=== VYSTUP PROGRAMU ===\n");
    return vm_run_ex(bc, stdout, VM_MAX_STEPS);
}

int vm_run_ex(const Bytecode *bc, FILE *out, long long max_steps) {
    if (bc == NULL || out == NULL || !bytecode_validate(bc)) {
        return VM_ERROR;
    }

    VM vm;
    vm.sp = 0;
    vm.ip = 0;
    vm.steps = 0;
    vm.error = 0;
    vm.temp_strings = NULL;
    vm.temp_count = 0;
    vm.temp_capacity = 0;
    for (int i = 0; i < VM_VARIABLES_SIZE; i++) {
        vm.variables[i] = make_none();
    }

    int halt = 0;
    while (vm.ip < bc->count && !halt && !vm.error) {
        const Instruction *in = &bc->instructions[vm.ip];
        int line = in->line;
        Value a;
        int cond;

        vm.steps++;
        if (max_steps > 0 && vm.steps > max_steps) {
            vm_error(&vm, line, "instruction limit exceeded (possible infinite loop)");
            break;
        }

        // Advance before executing so jump opcodes can overwrite vm.ip directly
        vm.ip++;

        switch (in->opcode) {
            case OP_PUSH_INT:
                vm_push(&vm, make_int(in->arg_int), line);
                break;
            case OP_PUSH_FLOAT:
                vm_push(&vm, make_float(in->arg_double), line);
                break;
            case OP_PUSH_STR:
                vm_push(&vm, make_string(in->arg_str), line);
                break;
            case OP_PUSH_CHAR:
                vm_push(&vm, make_char(in->arg_int), line);
                break;
            case OP_PUSH_BOOL:
                vm_push(&vm, make_bool(in->arg_int != 0), line);
                break;
            case OP_POP:
                vm_pop(&vm, line);
                break;

            case OP_LOAD:
                if (in->arg_int < 0 || in->arg_int >= VM_VARIABLES_SIZE) {
                    vm_error(&vm, line, "invalid variable address %lld", in->arg_int);
                } else if (vm.variables[in->arg_int].type == VAL_NONE) {
                    vm_error(&vm, line, "variable (address %lld) used before it was set",
                             in->arg_int);
                } else {
                    vm_push(&vm, vm.variables[in->arg_int], line);
                }
                break;
            case OP_STORE:
                a = vm_pop(&vm, line);
                if (vm.error) {
                    break;
                }
                if (in->arg_int < 0 || in->arg_int >= VM_VARIABLES_SIZE) {
                    vm_error(&vm, line, "invalid variable address %lld", in->arg_int);
                } else {
                    vm.variables[in->arg_int] = a;
                }
                break;

            case OP_ADD:
                exec_add(&vm, line);
                break;
            case OP_SUB:
            case OP_MUL:
            case OP_DIV:
            case OP_MOD:
                exec_binary_math(&vm, in->opcode, line);
                break;
            case OP_NEG:
                a = vm_pop(&vm, line);
                if (vm.error) {
                    break;
                }
                if (is_integer(a)) {
                    vm_push(&vm, make_int(-a.i), line);
                } else if (a.type == VAL_FLOAT) {
                    vm_push(&vm, make_float(-a.f), line);
                } else {
                    vm_error(&vm, line, "cannot negate type %s", type_name(a));
                }
                break;

            case OP_EQ:
            case OP_NEQ:
            case OP_LT:
            case OP_GT:
            case OP_LE:
            case OP_GE:
                exec_compare(&vm, in->opcode, line);
                break;

            case OP_AND:
            case OP_OR:
                exec_logic_binary(&vm, in->opcode, line);
                break;
            case OP_NOT:
                a = vm_pop(&vm, line);
                if (vm.error) {
                    break;
                }
                if (!is_true(a, &cond)) {
                    vm_error(&vm, line, "logical operand must be bool");
                } else {
                    vm_push(&vm, make_bool(!cond), line);
                }
                break;

            case OP_BIT_AND:
            case OP_BIT_OR:
                exec_bitwise(&vm, in->opcode, line);
                break;

            case OP_TO_INT:
                exec_to_int(&vm, line);
                break;
            case OP_TO_FLOAT:
                exec_to_float(&vm, line);
                break;

            case OP_JMP:
                vm.ip = (int)in->arg_int;
                break;
            case OP_JMP_FALSE:
            case OP_JMP_TRUE:
                a = vm_pop(&vm, line);
                if (vm.error) {
                    break;
                }
                if (!is_true(a, &cond)) {
                    vm_error(&vm, line, "condition must be bool");
                } else if ((in->opcode == OP_JMP_FALSE && !cond) ||
                           (in->opcode == OP_JMP_TRUE && cond)) {
                    vm.ip = (int)in->arg_int;
                }
                break;

            case OP_PRINT:
                exec_print(&vm, out, line);
                break;
            case OP_HALT:
                halt = 1;
                break;

            default:
                vm_error(&vm, line, "unknown instruction %d", (int)in->opcode);
                break;
        }
    }

    fflush(out);

    for (int i = 0; i < vm.temp_count; i++) {
        free(vm.temp_strings[i]);
    }
    free(vm.temp_strings);

    return vm.error ? VM_ERROR : VM_OK;
}
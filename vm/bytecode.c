#include "bytecode.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

// Must stay in the same order as enum OpCode in bytecode.h
static const char *OPCODE_NAMES[OP_COUNT] = {
    "PUSH_INT", "PUSH_FLOAT", "PUSH_STR", "PUSH_CHAR", "PUSH_BOOL", "POP",
    "LOAD", "STORE",
    "ADD", "SUB", "MUL", "DIV", "MOD", "NEG",
    "EQ", "NEQ", "LT", "GT", "LE", "GE",
    "AND", "OR", "NOT",
    "BIT_AND", "BIT_OR",
    "TO_INT", "TO_FLOAT",
    "JMP", "JMP_FALSE", "JMP_TRUE",
    "PRINT", "HALT"
};

const char *opcode_name(OpCode op) {
    if ((int)op < 0 || op >= OP_COUNT) {
        return "???";
    }
    return OPCODE_NAMES[op];
}

OperandKind opcode_operand(OpCode op) {
    switch (op) {
        case OP_PUSH_INT:
        case OP_PUSH_CHAR:
        case OP_PUSH_BOOL:
        case OP_LOAD:
        case OP_STORE:
        case OP_JMP:
        case OP_JMP_FALSE:
        case OP_JMP_TRUE:
            return OPERAND_INT;
        case OP_PUSH_FLOAT:
            return OPERAND_DOUBLE;
        case OP_PUSH_STR:
            return OPERAND_STR;
        default:
            return OPERAND_NONE;
    }
}

int opcode_from_name(const char *name) {
    for (int i = 0; i < OP_COUNT; i++) {
        const char *a = OPCODE_NAMES[i];
        const char *b = name;
        while (*a != '\0' && *b != '\0' && *a == toupper((unsigned char)*b)) {
            a++;
            b++;
        }
        if (*a == '\0' && *b == '\0') {
            return i;
        }
    }
    return -1;
}

Bytecode *bytecode_create(void) {
    return (Bytecode *)calloc(1, sizeof(Bytecode));
}

void bytecode_free(Bytecode *bc) {
    if (bc == NULL) {
        return;
    }
    for (int i = 0; i < bc->count; i++) {
        free(bc->instructions[i].arg_str);
    }
    free(bc->instructions);
    free(bc);
}

// Appends an instruction and doubles capacity when full; shared by all emit helpers
static int add_instruction(Bytecode *bc, OpCode op, long long arg_int,
                           double arg_double, char *arg_str, int line) {
    if (bc == NULL) {
        return -1;
    }
    if (bc->count == bc->capacity) {
        int new_capacity = (bc->capacity == 0) ? 64 : bc->capacity * 2;
        Instruction *tmp = (Instruction *)realloc(bc->instructions,
                                                  (size_t)new_capacity * sizeof(Instruction));
        if (tmp == NULL) {
            return -1;
        }
        bc->instructions = tmp;
        bc->capacity = new_capacity;
    }

    Instruction *in = &bc->instructions[bc->count];
    in->opcode = op;
    in->arg_int = arg_int;
    in->arg_double = arg_double;
    in->arg_str = arg_str;
    in->line = line;

    bc->count++;
    return bc->count - 1;
}

int bytecode_emit(Bytecode *bc, OpCode op, int line) {
    return add_instruction(bc, op, 0, 0.0, NULL, line);
}

int bytecode_emit_int(Bytecode *bc, OpCode op, long long value, int line) {
    return add_instruction(bc, op, value, 0.0, NULL, line);
}

int bytecode_emit_double(Bytecode *bc, double value, int line) {
    return add_instruction(bc, OP_PUSH_FLOAT, 0, value, NULL, line);
}

int bytecode_emit_str(Bytecode *bc, const char *text, int line) {
    if (text == NULL) {
        return -1;
    }
    size_t len = strlen(text);
    char *copy = (char *)malloc(len + 1);
    if (copy == NULL) {
        return -1;
    }
    memcpy(copy, text, len + 1);

    int index = add_instruction(bc, OP_PUSH_STR, 0, 0.0, copy, line);
    if (index < 0) {
        free(copy);
    }
    return index;
}

int bytecode_next(const Bytecode *bc) {
    if (bc == NULL) {
        return 0;
    }
    return bc->count;
}

void bytecode_patch(Bytecode *bc, int index, int target) {
    if (bc == NULL || index < 0 || index >= bc->count) {
        return;
    }
    bc->instructions[index].arg_int = target;
}

int bytecode_validate(const Bytecode *bc) {
    if (bc == NULL) {
        return 0;
    }
    for (int i = 0; i < bc->count; i++) {
        const Instruction *in = &bc->instructions[i];

        if ((int)in->opcode < 0 || in->opcode >= OP_COUNT) {
            fprintf(stderr, "Bytecode error: neplatna instrukce na indexu %d\n", i);
            return 0;
        }
        // Jump targets may point to any instruction or right past the end (program exit)
        if (in->opcode == OP_JMP || in->opcode == OP_JMP_FALSE || in->opcode == OP_JMP_TRUE) {
            if (in->arg_int < 0 || in->arg_int > bc->count) {
                fprintf(stderr, "Bytecode error: skok na indexu %d ma neplatny cil %lld\n",
                        i, in->arg_int);
                return 0;
            }
        }
        if (in->opcode == OP_PUSH_STR && in->arg_str == NULL) {
            fprintf(stderr, "Bytecode error: PUSH_STR na indexu %d nema retezec\n", i);
            return 0;
        }
    }
    return 1;
}

static void print_quoted(FILE *out, const char *s) {
    fputc('"', out);
    for (; *s != '\0'; s++) {
        if (*s == '\n') {
            fputs("\\n", out);
        } else if (*s == '\t') {
            fputs("\\t", out);
        } else if (*s == '\r') {
            fputs("\\r", out);
        } else if (*s == '"') {
            fputs("\\\"", out);
        } else if (*s == '\\') {
            fputs("\\\\", out);
        } else {
            fputc(*s, out);
        }
    }
    fputc('"', out);
}

void bytecode_fprint(const Bytecode *bc, FILE *out) {
    if (bc == NULL || out == NULL) {
        return;
    }
    for (int i = 0; i < bc->count; i++) {
        const Instruction *in = &bc->instructions[i];

        fprintf(out, "%04d: %-10s", i, opcode_name(in->opcode));

        switch (opcode_operand(in->opcode)) {
            case OPERAND_INT:
                fprintf(out, " %lld", in->arg_int);
                break;
            case OPERAND_DOUBLE:
                fprintf(out, " %.17g", in->arg_double);
                break;
            case OPERAND_STR:
                fputc(' ', out);
                print_quoted(out, in->arg_str != NULL ? in->arg_str : "");
                break;
            default:
                break;
        }
        if (in->line > 0) {
            fprintf(out, " @%d", in->line);
        }
        fputc('\n', out);
    }
}

void bytecode_print(const Bytecode *bc) {
    bytecode_fprint(bc, stdout);
}

int bytecode_save_to_file(const Bytecode *bc, const char *filename) {
    if (bc == NULL || filename == NULL) {
        return 0;
    }
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        fprintf(stderr, "Error: nepodarilo se otevrit soubor '%s' pro zapis\n", filename);
        return 0;
    }
    fprintf(f, "# T++ mezikod (%d instrukci)\n", bc->count);
    bytecode_fprint(bc, f);
    fclose(f);
    return 1;
}

static char *read_whole_file(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (f == NULL) {
        fprintf(stderr, "Error: nepodarilo se otevrit soubor '%s'\n", filename);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size < 0) {
        fclose(f);
        return NULL;
    }
    char *buffer = (char *)malloc((size_t)size + 1);
    if (buffer == NULL) {
        fclose(f);
        return NULL;
    }
    size_t got = fread(buffer, 1, (size_t)size, f);
    buffer[got] = '\0';
    fclose(f);
    return buffer;
}

static char *skip_spaces(char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\r') {
        p++;
    }
    return p;
}

// Parses a quoted string literal with escape sequences; returns heap string or NULL on error
static char *parse_str_operand(char **cursor, int line_no, const char *op_name) {
    char *p = *cursor;
    if (*p != '"') {
        fprintf(stderr, "Bytecode error at line %d: %s potrebuje retezec v uvozovkach\n",
                line_no, op_name);
        return NULL;
    }
    p++;

    char *out = (char *)malloc(strlen(p) + 1);
    if (out == NULL) {
        return NULL;
    }

    size_t len = 0;
    int closed = 0;
    while (*p != '\0') {
        if (*p == '"') {
            closed = 1;
            p++;
            break;
        }
        if (*p == '\\' && p[1] != '\0') {
            p++;
            if (*p == 'n')      out[len++] = '\n';
            else if (*p == 't') out[len++] = '\t';
            else if (*p == 'r') out[len++] = '\r';
            else                out[len++] = *p;
            p++;
        } else {
            out[len++] = *p++;
        }
    }
    out[len] = '\0';

    if (!closed) {
        fprintf(stderr, "Bytecode error at line %d: retezec neni ukoncen\n", line_no);
        free(out);
        return NULL;
    }

    *cursor = p;
    return out;
}

// Parses optional "@line" suffix and ensures only whitespace or '#' comment follows
static int parse_optional_src_line(char **cursor, int *out_line, int line_no) {
    char *p = skip_spaces(*cursor);
    char *end = NULL;
    int src_line = 0;

    if (*p == '@') {
        src_line = (int)strtol(p + 1, &end, 10);
        p = skip_spaces(end);
    }

    if (*p != '\0' && *p != '#') {
        fprintf(stderr, "Bytecode error at line %d: necekany text '%s'\n", line_no, p);
        return 0;
    }

    *cursor = p;
    *out_line = src_line;
    return 1;
}

// line_no is the line in the text IR file (used only for error reporting)
static int parse_line(Bytecode *bc, char *p, int line_no) {
    char name[32];
    int n = 0;
    char *end = NULL;
    long long ival = 0;
    double dval = 0.0;
    char *sval = NULL;
    int src_line = 0;

    p = skip_spaces(p);
    if (*p == '\0' || *p == '#') {
        return 1;
    }

    // Skip optional line index prefix like "0004:"
    char *q = p;
    while (isdigit((unsigned char)*q)) {
        q++;
    }
    if (q != p && *q == ':') {
        p = skip_spaces(q + 1);
    }

    while (isalnum((unsigned char)*p) || *p == '_') {
        if (n < (int)sizeof(name) - 1) {
            name[n++] = *p;
        }
        p++;
    }
    name[n] = '\0';

    int op = opcode_from_name(name);
    if (op < 0) {
        fprintf(stderr, "Bytecode error at line %d: neznama instrukce '%s'\n", line_no, name);
        return 0;
    }
    p = skip_spaces(p);

    OperandKind kind = opcode_operand((OpCode)op);
    if (kind == OPERAND_INT) {
        ival = strtoll(p, &end, 10);
        if (end == p) {
            fprintf(stderr, "Bytecode error at line %d: %s potrebuje cele cislo\n",
                    line_no, name);
            return 0;
        }
        p = end;
    } else if (kind == OPERAND_DOUBLE) {
        dval = strtod(p, &end);
        if (end == p) {
            fprintf(stderr, "Bytecode error at line %d: %s potrebuje cislo\n", line_no, name);
            return 0;
        }
        p = end;
    } else if (kind == OPERAND_STR) {
        sval = parse_str_operand(&p, line_no, name);
        if (sval == NULL) {
            return 0;
        }
    }

    if (!parse_optional_src_line(&p, &src_line, line_no)) {
        free(sval);
        return 0;
    }

    int result = (kind == OPERAND_STR)
        ? add_instruction(bc, (OpCode)op, 0, 0.0, sval, src_line)
        : add_instruction(bc, (OpCode)op, ival, dval, NULL, src_line);

    if (result < 0) {
        free(sval);
        return 0;
    }
    return 1;
}

Bytecode *bytecode_load_from_file(const char *filename) {
    char *text = read_whole_file(filename);
    if (text == NULL) {
        return NULL;
    }

    Bytecode *bc = bytecode_create();
    if (bc == NULL) {
        free(text);
        return NULL;
    }

    char *cur = text;
    int line_no = 1;
    while (*cur != '\0') {
        char *nl = strchr(cur, '\n');
        if (nl != NULL) {
            *nl = '\0';
        }
        if (!parse_line(bc, cur, line_no)) {
            bytecode_free(bc);
            free(text);
            return NULL;
        }
        if (nl == NULL) {
            break;
        }
        cur = nl + 1;
        line_no++;
    }
    free(text);

    if (!bytecode_validate(bc)) {
        bytecode_free(bc);
        return NULL;
    }
    return bc;
}
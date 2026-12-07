#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "token.h"
#include "lexer.h"
#include "error.h"

typedef struct {
    const char *input;
    int pos;
    int line;
    tokenList_t *tokens;
} lexer_ctx_t;

const char* tokenTypeToString(tokenType_t type) {
    static const char* names[] = {
        "TOK_TYPE_INT",
        "TOK_TYPE_UINT",
        "TOK_TYPE_INT_8",
        "TOK_TYPE_INT_16",
        "TOK_TYPE_INT_32",
        "TOK_TYPE_FLOAT",
        "TOK_TYPE_CHAR",
        "TOK_TYPE_CHAR_ARRAY",
        "TOK_TYPE_BOOL",

        "TOK_TYPE_IF",
        "TOK_TYPE_ELSE",
        "TOK_TYPE_WHILE",
        "TOK_TYPE_SKIP",
        "TOK_TYPE_STOP",
        "TOK_TYPE_RETURN",
        "TOK_TYPE_PRINT",
        "TOK_TYPE_TRUE",
        "TOK_TYPE_FALSE",

        "TOK_TYPE_IDENTIFIER",
        "TOK_TYPE_INT_LIT",
        "TOK_TYPE_FLOAT_LIT",
        "TOK_TYPE_CHAR_LIT",
        "TOK_TYPE_STRING_LIT",

        "TOK_TYPE_ARROW",
        "TOK_TYPE_PLUS",
        "TOK_TYPE_MINUS",
        "TOK_TYPE_MULTIPLY",
        "TOK_TYPE_DIVIDE",
        "TOK_TYPE_MODULO",

        "TOK_TYPE_EQ",
        "TOK_TYPE_NEQ",
        "TOK_TYPE_LT",
        "TOK_TYPE_GT",
        "TOK_TYPE_LTE",
        "TOK_TYPE_GTE",

        "TOK_TYPE_AND",
        "TOK_TYPE_OR",
        "TOK_TYPE_NOT",
        "TOK_TYPE_BIT_AND",
        "TOK_TYPE_BIT_OR",

        "TOK_TYPE_COLON",
        "TOK_TYPE_SEMICOLON",
        "TOK_TYPE_COMMA",
        "TOK_TYPE_LPAREN",
        "TOK_TYPE_RPAREN",
        "TOK_TYPE_LBRACE",
        "TOK_TYPE_RBRACE",
        "TOK_TYPE_LBRACKET",
        "TOK_TYPE_RBRACKET",

        "TOK_TYPE_EOF",
        "TOK_TYPE_UNKNOWN"
    };

    if (type >= 0 && type <= TOK_TYPE_UNKNOWN) {
        return names[type];
    }
    return "INVALID_TOKEN";
}

void addToken(tokenList_t *list, tokenType_t type, char *lexeme, int int_val, double float_val, int line) {
    if (list->count >= list->capacity) {
        list->capacity *= 2;
        list->tokens = realloc(list->tokens, list->capacity * sizeof(token_t));
    }

    list->tokens[list->count].type = type;
    list->tokens[list->count].lexeme = lexeme;
    list->tokens[list->count].int_val = int_val;
    list->tokens[list->count].float_val = float_val;
    list->tokens[list->count].line = line;

    list->count++;
}

static void emitToken(lexer_ctx_t *ctx, tokenType_t type, char *lexeme, int int_val, double float_val) {
    addToken(ctx->tokens, type, lexeme, int_val, float_val, ctx->line);
}

static char* copySlice(const char *src, int start, int end) {
    int len = end - start;
    char *out = malloc((size_t)len + 1);
    memcpy(out, src + start, (size_t)len);
    out[len] = '\0';
    return out;
}

static void scanNumber(lexer_ctx_t *ctx) {
    int start = ctx->pos;
    while (isdigit((unsigned char)ctx->input[ctx->pos])) {
        ctx->pos++;
    }

    // Require a digit after '.' so trailing dots aren't swallowed as floats
    if (ctx->input[ctx->pos] == '.' && isdigit((unsigned char)ctx->input[ctx->pos + 1])) {
        ctx->pos++;
        while (isdigit((unsigned char)ctx->input[ctx->pos])) {
            ctx->pos++;
        }
        double val = strtod(&ctx->input[start], NULL);
        emitToken(ctx, TOK_TYPE_FLOAT_LIT, NULL, 0, val);
    } else {
        int val = (int)strtol(&ctx->input[start], NULL, 10);
        emitToken(ctx, TOK_TYPE_INT_LIT, NULL, val, 0.0);
    }
}

static void scanCharLiteral(lexer_ctx_t *ctx) {
    ctx->pos++; // skip opening quote
    if (ctx->input[ctx->pos] != '\'' && ctx->input[ctx->pos] != '\0' && ctx->input[ctx->pos] != '\n') {
        char c = ctx->input[ctx->pos];
        ctx->pos++;
        if (ctx->input[ctx->pos] == '\'') {
            ctx->pos++;
            emitToken(ctx, TOK_TYPE_CHAR_LIT, NULL, (int)c, 0.0);
            return;
        }
    }
    emitToken(ctx, TOK_TYPE_UNKNOWN, NULL, 0, 0.0);
}

static void scanStringLiteral(lexer_ctx_t *ctx) {
    ctx->pos++; // skip opening quote
    int start = ctx->pos;

    while (ctx->input[ctx->pos] != '"' && ctx->input[ctx->pos] != '\0' && ctx->input[ctx->pos] != '\n') {
        ctx->pos++;
    }

    if (ctx->input[ctx->pos] == '"') {
        char *str = copySlice(ctx->input, start, ctx->pos);
        ctx->pos++;
        emitToken(ctx, TOK_TYPE_STRING_LIT, str, 0, 0.0);
    } else {
        emitToken(ctx, TOK_TYPE_UNKNOWN, NULL, 0, 0.0);
        errorReport(ERR_LEXICAL, ctx->line, "Chyba v textu");
    }
}

static tokenType_t matchKeyword(const char *word) {
    if (strcmp(word, "int") == 0) return TOK_TYPE_INT;
    if (strcmp(word, "uint") == 0) return TOK_TYPE_UINT;
    if (strcmp(word, "int_8") == 0) return TOK_TYPE_INT_8;
    if (strcmp(word, "int_16") == 0) return TOK_TYPE_INT_16;
    if (strcmp(word, "int_32") == 0) return TOK_TYPE_INT_32;
    if (strcmp(word, "float") == 0) return TOK_TYPE_FLOAT;
    if (strcmp(word, "char") == 0) return TOK_TYPE_CHAR;
    if (strcmp(word, "bool") == 0) return TOK_TYPE_BOOL;
    if (strcmp(word, "if") == 0) return TOK_TYPE_IF;
    if (strcmp(word, "else") == 0) return TOK_TYPE_ELSE;
    if (strcmp(word, "while") == 0) return TOK_TYPE_WHILE;
    if (strcmp(word, "skip") == 0) return TOK_TYPE_SKIP;
    if (strcmp(word, "stop") == 0) return TOK_TYPE_STOP;
    if (strcmp(word, "return") == 0) return TOK_TYPE_RETURN;
    if (strcmp(word, "print") == 0) return TOK_TYPE_PRINT;
    if (strcmp(word, "true") == 0) return TOK_TYPE_TRUE;
    if (strcmp(word, "false") == 0) return TOK_TYPE_FALSE;
    return TOK_TYPE_IDENTIFIER;
}

static void scanWord(lexer_ctx_t *ctx) {
    int start = ctx->pos;
    while (isalnum((unsigned char)ctx->input[ctx->pos]) || ctx->input[ctx->pos] == '_') {
        ctx->pos++;
    }

    char *word = copySlice(ctx->input, start, ctx->pos);

    // Handle char[] as a single type token
    if (strcmp(word, "char") == 0 && ctx->input[ctx->pos] == '[' && ctx->input[ctx->pos + 1] == ']') {
        ctx->pos += 2;
        free(word);
        emitToken(ctx, TOK_TYPE_CHAR_ARRAY, NULL, 0, 0.0);
        return;
    }

    tokenType_t type = matchKeyword(word);
    if (type == TOK_TYPE_IDENTIFIER) {
        emitToken(ctx, TOK_TYPE_IDENTIFIER, word, 0, 0.0);
    } else {
        int bool_val = (type == TOK_TYPE_TRUE) ? 1 : 0;
        free(word);
        emitToken(ctx, type, NULL, bool_val, 0.0);
    }
}

static int scanOperatorOrDelimiter(lexer_ctx_t *ctx) {
    char c = ctx->input[ctx->pos];
    char next = ctx->input[ctx->pos + 1];

    if (c == '/') {
        if (next == '/') {
            ctx->pos += 2;
            while (ctx->input[ctx->pos] != '\n' && ctx->input[ctx->pos] != '\0') {
                ctx->pos++;
            }
        } else {
            emitToken(ctx, TOK_TYPE_DIVIDE, NULL, 0, 0.0);
            ctx->pos++;
        }
        return 1;
    }

    if (c == '-') {
        if (next == '>') {
            emitToken(ctx, TOK_TYPE_ARROW, NULL, 0, 0.0);
            ctx->pos += 2;
        } else {
            emitToken(ctx, TOK_TYPE_MINUS, NULL, 0, 0.0);
            ctx->pos++;
        }
        return 1;
    }

    if (c == '>') {
        if (next == '=') {
            emitToken(ctx, TOK_TYPE_GTE, NULL, 0, 0.0);
            ctx->pos += 2;
        } else {
            emitToken(ctx, TOK_TYPE_GT, NULL, 0, 0.0);
            ctx->pos++;
        }
        return 1;
    }

    if (c == '<') {
        if (next == '=') {
            emitToken(ctx, TOK_TYPE_LTE, NULL, 0, 0.0);
            ctx->pos += 2;
        } else {
            emitToken(ctx, TOK_TYPE_LT, NULL, 0, 0.0);
            ctx->pos++;
        }
        return 1;
    }

    if (c == '=') {
        if (next == '=') {
            emitToken(ctx, TOK_TYPE_EQ, NULL, 0, 0.0);
            ctx->pos += 2;
        } else {
            emitToken(ctx, TOK_TYPE_UNKNOWN, NULL, 0, 0.0);
            errorReport(ERR_LEXICAL, ctx->line, "Samostatne '=' v jazyku neexistuje. Meli jste na mysli '->'?");
            ctx->pos++;
        }
        return 1;
    }

    if (c == '!') {
        if (next == '=') {
            emitToken(ctx, TOK_TYPE_NEQ, NULL, 0, 0.0);
            ctx->pos += 2;
        } else {
            emitToken(ctx, TOK_TYPE_NOT, NULL, 0, 0.0);
            ctx->pos++;
        }
        return 1;
    }

    if (c == '&') {
        if (next == '&') {
            emitToken(ctx, TOK_TYPE_AND, NULL, 0, 0.0);
            ctx->pos += 2;
        } else {
            emitToken(ctx, TOK_TYPE_BIT_AND, NULL, 0, 0.0);
            ctx->pos++;
        }
        return 1;
    }

    if (c == '|') {
        if (next == '|') {
            emitToken(ctx, TOK_TYPE_OR, NULL, 0, 0.0);
            ctx->pos += 2;
        } else {
            emitToken(ctx, TOK_TYPE_BIT_OR, NULL, 0, 0.0);
            ctx->pos++;
        }
        return 1;
    }

    tokenType_t single = TOK_TYPE_UNKNOWN;
    switch (c) {
        case '+': single = TOK_TYPE_PLUS; break;
        case '*': single = TOK_TYPE_MULTIPLY; break;
        case '%': single = TOK_TYPE_MODULO; break;
        case ';': single = TOK_TYPE_SEMICOLON; break;
        case ',': single = TOK_TYPE_COMMA; break;
        case ')': single = TOK_TYPE_RPAREN; break;
        case '(': single = TOK_TYPE_LPAREN; break;
        case '{': single = TOK_TYPE_LBRACE; break;
        case '}': single = TOK_TYPE_RBRACE; break;
        case '[': single = TOK_TYPE_LBRACKET; break;
        case ']': single = TOK_TYPE_RBRACKET; break;
        case ':': single = TOK_TYPE_COLON; break;
        default: return 0;
    }

    emitToken(ctx, single, NULL, 0, 0.0);
    ctx->pos++;
    return 1;
}

static void scanNextToken(lexer_ctx_t *ctx) {
    char c = ctx->input[ctx->pos];

    if (c == '\n') {
        ctx->line++;
        ctx->pos++;
        return;
    }

    if (isspace((unsigned char)c)) {
        ctx->pos++;
        return;
    }

    if (isdigit((unsigned char)c)) {
        scanNumber(ctx);
        return;
    }

    if (c == '\'') {
        scanCharLiteral(ctx);
        return;
    }

    if (c == '"') {
        scanStringLiteral(ctx);
        return;
    }

    if (isalpha((unsigned char)c) || c == '_') {
        scanWord(ctx);
        return;
    }

    if (scanOperatorOrDelimiter(ctx)) {
        return;
    }

    errorLexicalChar(ctx->line, c);
    emitToken(ctx, TOK_TYPE_UNKNOWN, NULL, 0, 0.0);
    errorReport(ERR_LEXICAL, ctx->line, "Chyba v kodu. Neidentifikovatelny znak");
    ctx->pos++;
}

tokenList_t* lexerTokenize(const char* input) {
    tokenList_t *list = malloc(sizeof(tokenList_t));
    list->count = 0;
    list->capacity = 32;
    list->tokens = malloc((size_t)list->capacity * sizeof(token_t));

    lexer_ctx_t ctx = {
        .input = input,
        .pos = 0,
        .line = 1,
        .tokens = list
    };

    while (ctx.input[ctx.pos] != '\0') {
        scanNextToken(&ctx);
    }

    emitToken(&ctx, TOK_TYPE_EOF, NULL, 0, 0.0);
    return list;
}

void lexerPrintTokenList(tokenList_t* list) {
    printf("\n=== VYPIS TOKENU (celkem: %d) ===\n", list->count);
    for (int i = 0; i < list->count; i++) {
        token_t t = list->tokens[i];

        printf("[%02d] Radek %2d | %-20s", i, t.line, tokenTypeToString(t.type));

        if (t.lexeme != NULL) {
            printf(" | Text: \"%s\"", t.lexeme);
        }
        if (t.type == TOK_TYPE_INT_LIT || t.type == TOK_TYPE_CHAR_LIT ||
            t.type == TOK_TYPE_TRUE || t.type == TOK_TYPE_FALSE) {
            printf(" | Int: %d", t.int_val);
        }
        if (t.type == TOK_TYPE_FLOAT_LIT) {
            printf(" | Float: %.4f", t.float_val);
        }
        printf("\n");
    }
    printf("=================================\n");
}

void lexerFree(tokenList_t* list) {
    if (list == NULL) return;
    for (int i = 0; i < list->count; i++) {
        if (list->tokens[i].lexeme != NULL) {
            free(list->tokens[i].lexeme);
        }
    }
    free(list->tokens);
    free(list);
}

int lexerSaveTokensToFile(const tokenList_t *list, const char *filename) {
    if (list == NULL || filename == NULL) return 0;

    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        fprintf(stderr, "Error: Could not create token file '%s'\n", filename);
        return 0;
    }

    fprintf(f, "%d\n", list->count);

    for (int i = 0; i < list->count; i++) {
        token_t t = list->tokens[i];
        const char *lex = (t.lexeme != NULL) ? t.lexeme : "-";

        // Keep fixed space-delimited columns so lexerLoadTokensFromFile can parse them back
        fprintf(f, "%d %s %d %d %.6f %s\n",
                (int)t.type,
                tokenTypeToString(t.type),
                t.line,
                t.int_val,
                t.float_val,
                lex);
    }

    fclose(f);
    return 1;
}

tokenList_t* lexerLoadTokensFromFile(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        fprintf(stderr, "Error: Could not open token file '%s'\n", filename);
        return NULL;
    }

    int count = 0;
    if (fscanf(f, "%d\n", &count) != 1 || count <= 0) {
        fclose(f);
        return NULL;
    }

    tokenList_t *list = malloc(sizeof(tokenList_t));
    list->count = 0;
    list->capacity = count;
    list->tokens = malloc((size_t)list->capacity * sizeof(token_t));

    for (int i = 0; i < count; i++) {
        int type_num, line, int_val;
        double float_val;
        char type_name_buf[64];
        char lex_buf[1024];

        if (fscanf(f, "%d %63s %d %d %lf %1023[^\n]\n",
                   &type_num, type_name_buf, &line, &int_val, &float_val, lex_buf) == 6) {

            char *lexeme = NULL;
            if (strcmp(lex_buf, "-") != 0) {
                lexeme = malloc(strlen(lex_buf) + 1);
                strcpy(lexeme, lex_buf);
            }
            addToken(list, (tokenType_t)type_num, lexeme, int_val, float_val, line);
        }
    }

    fclose(f);
    return list;
}
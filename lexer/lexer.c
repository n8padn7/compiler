#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "token.h"
#include "lexer.h"
#include "error.h"

#include <ctype.h>
// Pomocna funkce, ktera prevede cislo enumu na citelny nazev tokenu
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

//Pridani tokenu
void addToken(tokenList_t *list, tokenType_t type, char *lexeme, int int_val, double float_val, int line) {
    // Zdvojnasobeni pole pokud ho zaplnime
    if (list->count >= list->capacity) {
        list->capacity *= 2;
        list->tokens = realloc(list->tokens, list->capacity * sizeof(token_t));
    }

    //zapsani noveho tokenu na konec radku
    list->tokens[list->count].type = type;
    list->tokens[list->count].lexeme = lexeme;
    list->tokens[list->count].int_val = int_val;
    list->tokens[list->count].float_val = float_val;
    list->tokens[list->count].line = line;

    list->count++;
}

//Projde vlozeny text a ztokenizuje ho
tokenList_t* lexerTokenize(const char* input) {

    tokenList_t *list = malloc(sizeof(tokenList_t));
    list->count = 0;
    list->capacity = 32;
    list->tokens = malloc(list->capacity * sizeof(token_t));

    int i = 0;
    int line = 1;

    while (input[i] != '\0') {
        if (input[i] == '\n') { //Konec řákdu
            line++;
            i++;
            continue;
        }
        if (isspace((unsigned char)input[i])) { //je-li mezera posun index
            i++;
            continue;
        }

        if (input[i] == '/') { //je-li / zkontroluj zdali se nejedna o komentar
            if (input[i + 1] == '/') {
                i+=2;
                while (input[i] != '\n' && input[i] != '\0') {
                    i++;
                }
                continue;
            }else {
                addToken(list, TOK_TYPE_DIVIDE,NULL,0,0.0,line);
                i++;
                continue;
            }
        }

        if (input[i] == '-') {
            if (input[i + 1] == '>') {
                addToken(list, TOK_TYPE_ARROW, NULL, 0, 0.0, line);
                i += 2;
            } else {
                addToken(list, TOK_TYPE_MINUS, NULL, 0, 0.0, line);
                i++;
            }
            continue;
        }



        if (input[i] == '>') {
            if (input[i + 1] == '=') {
                addToken(list, TOK_TYPE_GTE, NULL, 0, 0.0, line);
                i+=2;
                continue;
            }else {
                addToken(list,TOK_TYPE_GT , NULL, 0, 0.0, line);
                i++;
                continue;
            }
        }

        if (input[i] == '<') {
            if (input[i + 1] == '=') {
                addToken(list, TOK_TYPE_LTE, NULL, 0, 0.0, line);
                i+=2;
                continue;
            }else {
                addToken(list,TOK_TYPE_LT , NULL, 0, 0.0, line);
                i++;
                continue;
            }
        }

        if (input[i] == '+') {
            addToken(list,TOK_TYPE_PLUS , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == '*') {
            addToken(list,TOK_TYPE_MULTIPLY , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == '%') {
            addToken(list,TOK_TYPE_MODULO , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == '=') {
            if (input[i + 1] == '=') {
                addToken(list, TOK_TYPE_EQ , NULL, 0, 0.0, line);
                i+=2;
                continue;
            }
            addToken(list,TOK_TYPE_UNKNOWN , NULL, 0, 0.0, line);
            errorReport(ERR_LEXICAL, line, "Samostatne '=' v jazyku neexistuje. Meli jste na mysli '->'?");
            i++;
            continue;
        }

        if (input[i] == '!') {
            if (input[i + 1] == '=') {
                addToken(list, TOK_TYPE_NEQ , NULL, 0, 0.0, line);
                i+=2;
                continue;
            }
            addToken(list,TOK_TYPE_NOT , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == '&') {
            if (input[i + 1] == '&') {
                addToken(list, TOK_TYPE_AND , NULL, 0, 0.0, line);
                i+=2;
                continue;
            }
            addToken(list,TOK_TYPE_BIT_AND , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == '|') {
            if (input[i + 1] == '|') {
                addToken(list, TOK_TYPE_OR , NULL, 0, 0.0, line);
                i+=2;
                continue;
            }
            addToken(list,TOK_TYPE_BIT_OR , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == ';') {
            addToken(list,TOK_TYPE_SEMICOLON , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == ',') {
            addToken(list,TOK_TYPE_COMMA , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == ')') {
            addToken(list,TOK_TYPE_RPAREN , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == '(') {
            addToken(list,TOK_TYPE_LPAREN , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == '{') {
            addToken(list,TOK_TYPE_LBRACE , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == '}') {
            addToken(list,TOK_TYPE_RBRACE , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == '[') {
            addToken(list,TOK_TYPE_LBRACKET , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == ']') {
            addToken(list,TOK_TYPE_RBRACKET , NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (input[i] == ':') {
            addToken(list, TOK_TYPE_COLON, NULL, 0, 0.0, line);
            i++;
            continue;
        }

        if (isdigit((unsigned char)input[i])) {
            int start = i;
            while (isdigit((unsigned char)input[i])) {
                i++;
            }

            if (input[i] == '.' && isdigit((unsigned char)input[i + 1])) {
                i++;
                while (isdigit((unsigned char)input[i])) {
                    i++;
                }
                double val = strtod(&input[start], NULL);
                addToken(list, TOK_TYPE_FLOAT_LIT, NULL, 0, val, line);
            } else {
                int val = (int)strtol(&input[start], NULL, 10);
                addToken(list, TOK_TYPE_INT_LIT, NULL, val, 0.0, line);
            }
            continue;
        }

        if (input[i] == '\'') {
            i++;
            if (input[i] != '\'' && input[i] != '\0' && input[i] != '\n') {
                char c = input[i];
                i++;
                if (input[i] == '\'') {
                    i++;
                    addToken(list, TOK_TYPE_CHAR_LIT, NULL, (int)c, 0.0, line);
                    continue;
                }
            }
            addToken(list, TOK_TYPE_UNKNOWN, NULL, 0, 0.0, line);
            continue;
        }

        if (input[i] == '"') {
            i++;
            int start = i;

            while (input[i] != '"' && input[i] != '\0' && input[i] != '\n') {
                i++;
            }

            if (input[i] == '"') {
                int len = i - start;
                char *str = malloc(len + 1);
                strncpy(str, &input[start], len);
                str[len] = '\0';

                i++;
                addToken(list, TOK_TYPE_STRING_LIT, str, 0, 0.0, line);
            } else {
                addToken(list, TOK_TYPE_UNKNOWN, NULL, 0, 0.0, line);
                errorReport(ERR_LEXICAL, line, "Chyba v textu");
            }
            continue;
        }

        if (isalpha((unsigned char)input[i]) || input[i] == '_') {
            int start = i;
            while (isalnum((unsigned char)input[i]) || input[i] == '_') {
                i++;
            }

            int len = i - start;
            char *word = malloc(len + 1);
            strncpy(word, &input[start], len);
            word[len] = '\0';

            if (strcmp(word, "char") == 0 && input[i] == '[' && input[i + 1] == ']') {
                i += 2;
                free(word);
                addToken(list, TOK_TYPE_CHAR_ARRAY, NULL, 0, 0.0, line);
                continue;
            }

            // Porovnani se vsemi klicovymi slovy a datovymi typy
            if (strcmp(word, "int") == 0) {
                addToken(list, TOK_TYPE_INT, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "uint") == 0) {
                addToken(list, TOK_TYPE_UINT, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "int_8") == 0) {
                addToken(list, TOK_TYPE_INT_8, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "int_16") == 0) {
                addToken(list, TOK_TYPE_INT_16, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "int_32") == 0) {
                addToken(list, TOK_TYPE_INT_32, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "float") == 0) {
                addToken(list, TOK_TYPE_FLOAT, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "char") == 0) {
                addToken(list, TOK_TYPE_CHAR, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "bool") == 0) {
                addToken(list, TOK_TYPE_BOOL, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "if") == 0) {
                addToken(list, TOK_TYPE_IF, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "else") == 0) {
                addToken(list, TOK_TYPE_ELSE, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "while") == 0) {
                addToken(list, TOK_TYPE_WHILE, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "skip") == 0) {
                addToken(list, TOK_TYPE_SKIP, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "stop") == 0) {
                addToken(list, TOK_TYPE_STOP, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "return") == 0) {
                addToken(list, TOK_TYPE_RETURN, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "print") == 0) {
                addToken(list, TOK_TYPE_PRINT, NULL, 0, 0.0, line);
                free(word);
            } else if (strcmp(word, "true") == 0) {
                addToken(list, TOK_TYPE_TRUE, NULL, 1, 0.0, line);
                free(word);
            } else if (strcmp(word, "false") == 0) {
                addToken(list, TOK_TYPE_FALSE, NULL, 0, 0.0, line);
                free(word);
            } else {
                addToken(list, TOK_TYPE_IDENTIFIER, word, 0, 0.0, line);
            }
            continue;
        }

        errorLexicalChar(line, input[i]);
        addToken(list,TOK_TYPE_UNKNOWN , NULL, 0, 0.0, line);
        errorReport(ERR_LEXICAL, line, "Chyba v kodu. Neidentifikovatelny znak");
        i++;
    }
    addToken(list, TOK_TYPE_EOF, NULL, 0, 0.0, line);
    return list;
}


//Pomocna funkce pro vypsani tokenu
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

//Uvolneni pameti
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

//Ulozeni tokenu do souboru
int lexerSaveTokensToFile(const tokenList_t *list, const char *filename) {
    if (list == NULL || filename == NULL) return 0;

    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        fprintf(stderr, "Error: Could not create token file '%s'\n", filename);
        return 0;
    }

    // 1. radek: celkovy pocet tokenu
    fprintf(f, "%d\n", list->count);

    // Dalsi radky: jednotlive tokeny
    for (int i = 0; i < list->count; i++) {
        token_t t = list->tokens[i];
        const char *lex = (t.lexeme != NULL) ? t.lexeme : "-";

        // Format: type_id type_name line int_val float_val lexeme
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

//Jednoduche nacteni souboru tokens.txt zpet do struktury tokenList_t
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
    list->tokens = malloc(list->capacity * sizeof(token_t));

    for (int i = 0; i < count; i++) {
        int type_num, line, int_val;
        double float_val;
        char type_name_buf[64];
        char lex_buf[1024];

        // Precteme prvnich 5 polozek a zbytek radku (az do '\n') precteme jako lexeme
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

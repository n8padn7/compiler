#include <stdio.h>
#include <stdlib.h>
#include "error.h"

static const char* errorTypeToString(errorType_t type) {
    switch (type) {
        case ERR_LEXICAL:  return "Lexical error";
        case ERR_SYNTAX:   return "Syntax error";
        case ERR_SEMANTIC: return "Semantic error";
        case ERR_RUNTIME:  return "Runtime error";
        default:           return "Error";
    }
}

// Basic Error reports
void errorReport(errorType_t type, int line, const char *message) {
    fprintf(stderr, "\n[%s at line %d]: %s\n", errorTypeToString(type), line, message);
    exit(EXIT_FAILURE);
}

//Lexer type error
void errorLexicalChar(int line, char badChar) {
    fprintf(stderr, "\n[Lexical error at line %d]: Unexpected character '%c'\n", line, badChar);
    exit(EXIT_FAILURE);
}

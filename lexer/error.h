#ifndef ERROR_H_INCLUDED
#define ERROR_H_INCLUDED

// Error categories across the compiler pipeline
typedef enum {
    ERR_LEXICAL,
    ERR_SYNTAX,
    ERR_SEMANTIC,
    ERR_RUNTIME
} errorType_t;

// Prints an error message with the line number and aborts execution
void errorReport(errorType_t type, int line, const char *message);

// Helper for reporting unexpected characters during lexing
void errorLexicalChar(int line, char badChar);

#endif
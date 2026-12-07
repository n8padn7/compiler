#ifndef LEXER_H_INCLUDED
#define LEXER_H_INCLUDED

#include "token.h"

// Scans source code into a list of tokens
tokenList_t* lexerTokenize(const char* input);

// Debug helper for printing tokens to stdout
void lexerPrintTokenList(tokenList_t* list);

// Frees token list memory and all stored lexemes
void lexerFree(tokenList_t* list);

// Serializes tokens to a file; returns 1 on success, 0 on failure
int lexerSaveTokensToFile(const tokenList_t *list, const char *filename);

// Loads previously saved tokens from disk
tokenList_t* lexerLoadTokensFromFile(const char *filename);

#endif
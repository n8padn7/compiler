#ifndef LEXER_H_INCLUDED
#define LEXER_H_INCLUDED
#include "token.h"

/*
 *Slouzi k ztokenizovani vlozeneho kodu
 */

//Ztokenizovani textu
tokenList_t* lexerTokenize(const char* input);

//Kontrola tokenu (pouze pro testing)
void lexerPrintTokenList(tokenList_t* list);

//Uvolní paměť
void lexerFree(tokenList_t* list);

// Ulozi seznam tokenu do souboru (vraci 1 pri uspechu, 0 pri chybe)
int lexerSaveTokensToFile(const tokenList_t *list, const char *filename);

// Funkce pro Parser: Nacte tokeny ze souboru zpet do pameti
tokenList_t* lexerLoadTokensFromFile(const char *filename);

#endif // LEXER_H_INCLUDED

#ifndef PARSER_H_INCLUDED
#define PARSER_H_INCLUDED

#include "ast.h"
#include "lexer/token.h"
#include "lexer/lexer.h"

// Parses a token list ending with TOK_TYPE_EOF into a root NODE_BLOCK AST,
// or returns NULL if a syntax error occurs (reported via errorReport).
ASTNode *parser_parse(const tokenList_t *tokens);

#endif // PARSER_H_INCLUDED
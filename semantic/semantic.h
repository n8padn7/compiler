#ifndef SEMANTIC_H_INCLUDED
#define SEMANTIC_H_INCLUDED

#include "parser/ast.h"
#include "semantic/symtable.h"

// Runs semantic checks over the AST and reports invalid types, scopes, or control flow
void semanticAnalyze(ASTNode *root, symTable_t *tab);

#endif


#ifndef CODEGEN_H_INCLUDED
#define CODEGEN_H_INCLUDED

#include "parser/ast.h"
#include "semantic/symtable.h"
#include "vm/bytecode.h"

// Lowers a semantically checked AST into bytecode instructions for the VM
Bytecode* codegenGenerate(ASTNode *root, symTable_t *tab);

#endif


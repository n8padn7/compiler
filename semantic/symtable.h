#ifndef SYMTABLE_H_INCLUDED
#define SYMTABLE_H_INCLUDED

#include "parser/ast.h"

typedef struct {
    char *name;
    DataType type;
    int address; // VM slot index assigned on insertion
} symbol_t;

// Dynamic symbol table tracking declared variables and their VM addresses
typedef struct {
    symbol_t *items;
    int count;
    int capacity;
} symTable_t;

// Allocates an empty symbol table
symTable_t* symtableCreate(void);

// Inserts a variable and returns its assigned address
int symtableAdd(symTable_t *tab, const char *name, DataType type);

// Looks up a symbol by name, or returns NULL if not found
symbol_t* symtableFind(const symTable_t *tab, const char *name);

// Frees the symbol table and all stored symbol names
void symtableFree(symTable_t *tab);

#endif // SYMTABLE_H_INCLUDED
#endif //COMPILER_SYMTABLE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantic/symtable.h"
#include "parser/ast.h"

#define SYMTABLE_INITIAL_CAPACITY 16

static char* dupName(const char *name) {
    size_t len = strlen(name);
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, name, len + 1);
    return copy;
}

static int symtableEnsureCapacity(symTable_t *tab) {
    if (tab->count < tab->capacity) {
        return 1;
    }

    int newCapacity = tab->capacity * 2;
    symbol_t *tmp = realloc(tab->items, (size_t)newCapacity * sizeof(symbol_t));
    if (tmp == NULL) {
        return 0;
    }

    tab->items = tmp;
    tab->capacity = newCapacity;
    return 1;
}

symTable_t* symtableCreate(void) {
    symTable_t *tab = malloc(sizeof(symTable_t));
    if (tab == NULL) {
        return NULL;
    }

    tab->count = 0;
    tab->capacity = SYMTABLE_INITIAL_CAPACITY;
    tab->items = malloc(sizeof(symbol_t) * (size_t)tab->capacity);
    if (tab->items == NULL) {
        free(tab);
        return NULL;
    }

    return tab;
}

symbol_t* symtableFind(const symTable_t *tab, const char *name) {
    if (tab == NULL || name == NULL) {
        return NULL;
    }

    for (int i = 0; i < tab->count; i++) {
        if (strcmp(tab->items[i].name, name) == 0) {
            return &tab->items[i];
        }
    }
    return NULL;
}

// Rejects duplicate names in the same table and assigns sequential VM slot addresses
int symtableAdd(symTable_t *tab, const char *name, DataType type) {
    if (tab == NULL || name == NULL) {
        return -1;
    }
    if (symtableFind(tab, name) != NULL) {
        return -1;
    }
    if (!symtableEnsureCapacity(tab)) {
        return -1;
    }

    char *copy = dupName(name);
    if (copy == NULL) {
        return -1;
    }

    int addr = tab->count;
    tab->items[addr].name = copy;
    tab->items[addr].type = type;
    tab->items[addr].address = addr;
    tab->count++;

    return addr;
}

void symtableFree(symTable_t *tab) {
    if (tab == NULL) {
        return;
    }

    for (int i = 0; i < tab->count; i++) {
        free(tab->items[i].name);
    }
    free(tab->items);
    free(tab);
}
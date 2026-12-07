#include <stdio.h>
#include <stdlib.h>

#include "lexer/lexer.h"
#include "lexer/token.h"
#include "parser/ast.h"
#include "parser/parser.h"
#include "semantic/symtable.h"
#include "semantic/semantic.h"
#include "semantic/codegen.h"
#include "vm/bytecode.h"
#include "vm/vm.h"


static char *read_file(const char *file_name)
{
    FILE *f = fopen(file_name, "rb");
    if (!f) {
        fprintf(stderr, "Chyba pri otevirani souboru: %s\n", file_name);
        return NULL;
    }

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long size = ftell(f);
    if (size < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }

    char *buffer = malloc((size_t)size + 1);
    if (!buffer) {
        fclose(f);
        return NULL;
    }

    size_t read_bytes = fread(buffer, 1, (size_t)size, f);
    buffer[read_bytes] = '\0';
    fclose(f);

    printf("--- Nacteny kod ---\n%s\n-------------------\n", buffer);
    return buffer;
}

static void cleanup_all(char *input, tokenList_t *tokens, ASTNode *root,
                        symTable_t *symtab, Bytecode *bc)
{
    if (bc) bytecode_free(bc);
    if (symtab) symtableFree(symtab);
    if (root) ast_free(root);
    if (tokens) lexerFree(tokens);
    free(input);
}

int main(void)
{
    char file_name[256];
    printf("Zadejte nazev zdrojoveho souboru:\n");
    if (scanf("%255s", file_name) != 1) {
        fprintf(stderr, "Chyba pri nacitani nazvu souboru.\n");
        return 1;
    }

    char *input = read_file(file_name);
    if (!input) {
        return 1;
    }

    tokenList_t *tokens = lexerTokenize(input);
    if (!tokens) {
        cleanup_all(input, NULL, NULL, NULL, NULL);
        return 1;
    }
    lexerPrintTokenList(tokens);

    ASTNode *root = parser_parse(tokens);
    if (!root) {
        cleanup_all(input, tokens, NULL, NULL, NULL);
        return 1;
    }
    printf("\n=== AST STROM ===\n");
    ast_print(root, 0);

    symTable_t *symtab = symtableCreate();
    if (!symtab) {
        cleanup_all(input, tokens, root, NULL, NULL);
        return 1;
    }

    semanticAnalyze(root, symtab);
    printf("\n[OK] Semanticka analyza dokoncena.\n");

    Bytecode *bc = codegenGenerate(root, symtab);
    if (!bc) {
        cleanup_all(input, tokens, root, symtab, NULL);
        return 1;
    }

    printf("\n=== BYTECODE ===\n");
    bytecode_print(bc);

    if (!bytecode_validate(bc)) {
        fprintf(stderr, "[CHYBA] Neplatny bytecode!\n");
        cleanup_all(input, tokens, root, symtab, bc);
        return 1;
    }

    printf("\n=== VYSTUP PROGRAMU (VM) ===\n");
    vm_run(bc);

    cleanup_all(input, tokens, root, symtab, bc);
    return 0;
}
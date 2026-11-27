/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Jan Blaška (xblaskj00)
 */

#include <stdio.h>
#include <stdlib.h>

#include "ast.h"
#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"
#include "symtable.h"
#include "token_array.h"

int main(int argc, char *argv[]) {
    FILE *input = NULL;

    if (argc == 1) {
        input = stdin;
    } else if (argc == 2) {
        input = fopen(argv[1], "r");
        if (input == NULL) {
            error_exit(ERR_INTERNAL, 0, "Chyba při otevírání souboru");
        }
    } else {
        error_exit(ERR_INTERNAL, 0, "Problém s argumenty");
    }

    // Lexikální analýza
    TokenArray tokens = scan_tokens(input);

    // Syntaktická analýza
    ASTNode *root = parse(&tokens);

    // Sémantická analýza
    SymTable seman;
    if (st_init(&seman) == false) {
        error_exit(ERR_INTERNAL, 0, "Chyba sémantické analýzy");
    }
    semantic_analyze(root, &seman);

    // Generování cílového kódu IFJcode26
    code_gen(root);

    // Úklid paměti na konci překladu
    node_free(root);
    // pro uvolnění AST
    free_token_array(&tokens);

    st_destroy(&seman);

    if (input != stdin) {
        fclose(input);
    }

    return 0;
}

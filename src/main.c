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
#include "token_array.h"

int main(int argc, char* argv[]) {
	FILE* input = NULL;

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
	TokenArray tokens = readProgram(input);

	// Syntaktická analýza
	ASTNode* root = parse(&tokens);

	// Sémantická analýza

	// Generování cílového kódu IFJcode26
	emit_header();
	// generate_code(root);

	// Úklid paměti na konci překladu
	node_free(root);
	// pro uvolnění AST
	FreeTokenArray(&tokens);

	if (input != stdin) {
		fclose(input);
	}

	return 0;
}
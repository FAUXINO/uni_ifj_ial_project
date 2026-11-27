/**
 * @file scanner-test.c
 * @brief Testovací soubor pro testovací spouštění scanner.c
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#include "error.h"
#include "scanner.h"
#include <stdlib.h>

int main(int argc, char *argv[]) {
    FILE *input = NULL;

    if (input == NULL) {
        error_exit(ERR_INTERNAL, 0, "Chyba při otevírání souboru");
    }

    if (argc == 1) {
        input = stdin;
    } else if (argc == 2) {
        input = fopen(argv[1], "r");
        if (input == NULL) {
            fprintf(stderr, "Chyba při otevírání souboru\n");
        }
    } else {
        fprintf(stderr, "Problém s argumenty!\n");
        exit(1);
    }

    scan_tokens(input);

    return 0;
} // konec funkce main
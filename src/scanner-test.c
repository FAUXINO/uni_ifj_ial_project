#include "scanner.h"
#include <stdlib.h>

int main(int argc, char* argv[]) {
    FILE* input = NULL;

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

    readProgram(input);

    return 0;
}  // konec funkce main
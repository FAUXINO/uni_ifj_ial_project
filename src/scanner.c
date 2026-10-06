#include <stdio.h>

void readProgram(FILE* input);

int main(int argc, char* argv[]) {
    FILE* input = NULL;

    if (argc == 1) {
        input = stdin;
    } else if (argc == 2) {
        input = fopen(argv[1], "r");
        if (input == NULL) {
            fprintf(stderr, "chyba při otevírání souboru");
        }
    }

    readProgram(input);

    return 0;
}  // konec funkce main

void readProgram(FILE* input) {
    /*
    TODO: bude jich víc, ale prozatím, viz. prezentace
    DEFINICE STAVŮ:
    0   = S
    1   = f1 (identifikátory)
    2   = f2 (int)
    33   = q3 (:)
    3  = f3 (=) -> :=
    4   = f4 (+)
    5   = f5 (*)
    6   = f6 (<)  
    7   = f7 (=) -> <=
    8   = f8 (>) -> <>

    */

    int state = 0;
    int c;  // aktuální znak

    while ((c = fgetc(input)) != EOF) {
        switch (state) {}
    }

}  // konec funkce readProgram
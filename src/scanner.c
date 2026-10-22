#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "token.h"
#include "token_array.h"
#include "zasobnik.h"

void readProgram(FILE* input);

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

void readProgram(FILE* input) {
    int state = 10;
    int c;  // aktuální znak

    bool isStartOfNewLine = true;

    TStack stack;
    InitStack(&stack);
    TData tdata;
    tdata.x = 0;
    Push(&stack, tdata);

    TokenArray tokenArray;
    InitTokenArray(&tokenArray);

    while ((c = fgetc(input)) != EOF) {
        switch (state) {
            case 0:
                if (isalpha(c)) {  // mala,velka pismen
                    state = 1;
                    ungetc(c, input);     // vrátí znak zpět do bufferu a posune
                                          // ukazatel zpět
                } else if (isdigit(c)) {  // cisla
                    state = 2;
                    ungetc(c, input);
                } else if (c == ':') {
                    state = 3;
                } else if (c == '+') {
                    state = 4;
                    ungetc(c, input);
                } else if (c == '-') {
                    state = 5;
                    ungetc(c, input);
                } else if (c == '*') {
                    state = 6;
                    ungetc(c, input);
                } else if (c == '/') {
                    state = 7;
                    ungetc(c, input);
                } else if (c == '<') {
                    state = 8;
                    ungetc(c, input);
                } else if (c == '>') {
                    state = 9;
                    ungetc(c, input);
                } else if (c == '\n') {
                    Token token;
                    token.type = TOKEN_NEWLINE;
                    AddToken(&tokenArray, token);
                    isStartOfNewLine = true;
                    state = 10;
                }
                break;
            case 1: {
                // TODO: číst znak po znaku, ty znaky vkládat do
                // toho bufferu, pokud v tom stavu narazím na
                // znak který tam nepatří:
                //   - ukončím slovo
                //   - porovnám s tabulkou KW
                //   - vytvořím token
                //   - vrátím znak který přerušil (unget)
                //   - stav 0
                // jinak načítám do bufferu a až narazím na mezeru, zkontroluju
                // jestli to je identifikátor nebo tak a udělám token na základě
                // tabulky.
                char* word = NULL;
                ungetc(c, input);

                // čtení slova
                if (fscanf(input, "%ms", &word) == 1) {
                    // printf("[Identificator, %s]\n", word);
                    Token token;
                    token.type = TOKEN_IDENTIFIER;
                    token.TokenData.string = word;
                    AddToken(&tokenArray, token);
                }

                state = 0;
                break;
            }
            case 2: {
                // TODO: číst znak po znaku, ty znaky vkládat do
                // toho bufferu, pokud v tom stavu narazím na
                // znak který tam nepatří:
                //   - ukončím slovo
                //   - porovnám s tabulkou KW
                //   - vytvořím token
                //   - vrátím znak který přerušil (unget)
                //   - stav 0
                // jinak načítám do bufferu a až narazím na mezeru, zkontroluju
                // jestli to je identifikátor nebo tak a udělám token na základě
                // tabulky.
                int num;
                ungetc(c, input);

                if (fscanf(input, "%d", &num) == 1) {
                    Token token;
                    token.type = TOKEN_INT_LITERAL;
                    token.TokenData.int_lit = num;
                    AddToken(&tokenArray, token);
                }
                state = 0;
                break;
            }
            case 3: {
                if (c == '=') printf("[Operator, :=]\n");
                state = 0;
                break;
            }
            case 4: {
                printf("[Operator, +]\n");
                state = 0;
                break;
            }
            case 5: {
                printf("[Operator, -]\n");
                state = 0;
                break;
            }
            case 6: {
                printf("[Operator, *]\n");
                state = 0;
                break;
            }
            case 7: {
                printf("[Operator, /]\n");
                state = 0;
                break;
            }
            case 8: {
                printf("[Operator, <]\n");
                state = 0;
                break;
            }
            case 9: {
                printf("[Operator, >]\n");
                state = 0;
                break;
            }
            case 10: {
                int count = 0;
                while (c != EOF && c == ' ') {
                    count++;  // počítá počet mezer před prvním slovem v řádku
                    c = fgetc(input);
                }

                if (c == '\n') {
                    state = 10;
                    break;
                }

                if (c == EOF) {
                    break;
                }

                if (IsEmpty(&stack) || count > Top(&stack).x) {
                    TData data;
                    data.x = count;
                    Push(&stack, data);

                    Token token;
                    token.type = TOKEN_INDENT;
                    AddToken(&tokenArray, token);

                } else if (!IsEmpty(&stack) && count < Top(&stack).x) {
                    while (Top(&stack).x > count) {
                        Pop(&stack);
                        Token token;
                        token.type = TOKEN_DEDENT;
                        AddToken(&tokenArray, token);
                    }

                    if (Top(&stack).x != count) {
                        fprintf(stderr, "Chyba v odsazení\n");
                        exit(1);
                    }
                }

                isStartOfNewLine = false;
                ungetc(c, input);
                state = 0;
                break;
            }
        }
    }

    Token token;
    if (!isStartOfNewLine) {
        token.type = TOKEN_NEWLINE;
        AddToken(&tokenArray, token);
    }

    while (Top(&stack).x > 0) {
        Pop(&stack);
        token.type = TOKEN_DEDENT;
        AddToken(&tokenArray, token);
    }

    token.type = TOKEN_EOF;
    AddToken(&tokenArray, token);

    Pop(&stack);

    PrintTokenArray(&tokenArray);
    FreeTokenArray(&tokenArray);
}  // konec funkce readProgram

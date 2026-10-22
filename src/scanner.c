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
    int state = 11;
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
        if (state == 0 && isStartOfNewLine) {
            int count = 0;
            while (c == ' ') {
                count++;
                c = fgetc(input);
            }

            if (c == '\n') continue; // prázdný řádek / mezery -skip 
            if (c == EOF) break;    // konec s mezerami 
        
            ungetc(c, input);
            isStartOfNewLine = false;
            continue;
        }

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
                    state = 12;
                } 

            case 1: {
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
                int count = 1;
                isStartOfNewLine = false;
                while ((c = fgetc(input)) != EOF && c == ' ')
                    count++;  // počítá počet mezer před prvním slovem v řádku

                if (count >= 0 && (IsEmpty(&stack) || count > Top(&stack).x)) {
                    printf("Větší: %d\n", count);
                    TData data;
                    data.x = count;
                    Push(&stack, data);

                    Token token;
                    token.type = TOKEN_INDENT;
                    AddToken(&tokenArray, token);

                } else if (!IsEmpty(&stack) && count < Top(&stack).x) {
                    printf("Menší: %d\n", count);

                    while (Top(&stack).x > count) {
                        Pop(&stack);
                        Token token;
                        token.type = TOKEN_DEDENT;
                        AddToken(&tokenArray, token);
                    }

                    if (Top(&stack).x != count) {
                        fprintf(stderr, "Chyba v odsazení");
                    }
                }

                case 11: {
                    if (tokenArray.size == 0) {
                        Token token;
                        token.type = TOKEN_NEWLINE;
                        AddToken(&tokenArray, token);
                    } else if (GetToken(&tokenArray, tokenArray.size - 1)
                                   .type != TOKEN_NEWLINE) {
                        Token token;
                        token.type = TOKEN_NEWLINE;
                        AddToken(&tokenArray, token);
                    }

                    isStartOfNewLine = false;
                    state = 0;
                    break;
                }
                case 12: {
                    if (tokenArray.size == 0) {
                        Token token;
                        token.type = TOKEN_NEWLINE;
                        AddToken(&tokenArray, token);
                    } else if (GetToken(&tokenArray, tokenArray.size - 1)
                                   .type != TOKEN_NEWLINE) {
                        Token token;
                        token.type = TOKEN_NEWLINE;
                        AddToken(&tokenArray, token);
                    }
                    state = 0;
                }
            }
        }
    }
    PrintTokenArray(&tokenArray);
}  // konec funkce readProgram
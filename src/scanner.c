#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "zasobnik.h"


void readProgram(FILE* input);

enum TType {
    // keywords
    TOKEN_DEF,
    TOKEN_DO,
    TOKEN_ELSE,
    TOKEN_IF,
    TOKEN_IMPORT,
    TOKEN_RETURN,
    TOKEN_THEN,
    TOKEN_VAL,
    TOKEN_VAR,
    TOKEN_WHILE,
    // keywords - typy
    TOKEN_INT,
    TOKEN_DOUBLE,
    TOKEN_STRING,
    TOKEN_UNIT,
    TOKEN_IDENTIFIER,
    // cisla
    TOKEN_INT_LITERAL,
    TOKEN_DOUBLE_LITERAL,
    TOKEN_STRING_LITERAL,
    // operatory
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MUL,
    TOKEN_DIV,
    TOKEN_LSSR,
    TOKEN_LSSREQL,
    TOKEN_MAIN,
    TOKEN_GRTR,
    TOKEN_GRTREQL,
    TOKEN_EQL,
    TOKEN_NEQL,
    // neoperatory
    TOKEN_ASSIGN,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_COMMA,
    TOKEN_COLON,
    TOKEN_SEMICOL,
    TOKEN_DOT,
    // ostatni
    TOKEN_NEWLINE,
    TOKEN_INDENT,
    TOKEN_DEDENT,
    TOKEN_EOF
};

typedef union data {
    int int_lit;
    double double_lit;
    char *string;
} Token_data;

typedef struct token {
    enum TType type;
    Token_data TokenData;
} Token;    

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
    int state = 0;
    int c;  // aktuální znak

    bool isStartOfNewLine = true;
    enum TType ttype = TOKEN_NEWLINE;
    printf("%d", ttype);

    TStack s;
    InitStack(&s);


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
                } else if ((c == ' ' && isStartOfNewLine)) {
                    state = 10;
                    ungetc(c, input);
                    isStartOfNewLine = false;
                } else if (c == '\n') {
                    isStartOfNewLine = true;
                    // if (poslední položka v poli != NEWLINE) {
                        //ttype = TOKEN_NEWLINE;
                        //printf("%d\n", ttype);
                    //}
                    
                    state = 0;
                } else if (c == EOF) {
                    state = 11;
                }
                break;

            case 1: {
                char* word = NULL;
                ungetc(c, input);

                // čtení slova
                if (fscanf(input, "%ms", &word) == 1) {
                    printf("[Identificator, %s]\n", word);
                }

                free(word);
                state = 0;
                break;
            }
            case 2: {
                int num;
                ungetc(c, input);

                if (fscanf(input, "%d", &num) == 1) {
                    printf("[Integer, %d]\n", num);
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
                int count = 1;isStartOfNewLine = false;
                while ((c = fgetc(input)) != EOF && c == ' ') count++; //počítá počet mezer před prvním slovem v řádku

                //stack řešení: 
                if (count >= 0 && (IsEmpty(&s) || count > Top(&s).x)) {
                    printf("Větší: %d\n", count);
                    TData data;
                    data.x=count;
                    Push(&s, data);
                } else if (!IsEmpty(&s) && count < Top(&s).x) {
                    printf("Menší: %d\n", count);
                }
            case 11: {
                isStartOfNewLine = true;
                    // if (poslední položka v poli != NEWLINE) {
                        //ttype = TOKEN_NEWLINE;
                        //printf("%d\n", ttype);
                    //}
                    
                state = 0;
            }

                
                ungetc(c, input);
                state = 0;
                break;
            }
        }
    }

}  // konec funkce readProgram
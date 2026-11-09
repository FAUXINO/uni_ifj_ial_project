#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "token.h"
#include "token_array.h"
#include "zasobnik.h"

typedef struct {
    const char* keyword;
    enum TType type;
} Keyword;

static const Keyword kwTable[] = {
    {"def", TOKEN_DEF},       {"do", TOKEN_DO},
    {"else", TOKEN_ELSE},     {"if", TOKEN_IF},
    {"import", TOKEN_IMPORT}, {"return", TOKEN_RETURN},
    {"then", TOKEN_THEN},     {"val", TOKEN_VAL},
    {"var", TOKEN_VAR},       {"while", TOKEN_WHILE},
    {"Int", TOKEN_INT},       {"Double", TOKEN_DOUBLE},
    {"String", TOKEN_STRING}, {"Unit", TOKEN_UNIT},
};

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
                if (isalpha(c) || c == '_') {  // mala,velka pismen a _
                    state = 1;
                    ungetc(c, input);     // vrátí znak zpět do bufferu a posune
                                          // ukazatel zpět
                } else if (isdigit(c)) {  // cisla
                    state = 2;
                    ungetc(c, input);
                } else if (c == '=') {
                    ungetc(c, input);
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
                } else if (c == ':') {
                    Token token;
                    token.type = TOKEN_COLON;
                    AddToken(&tokenArray, token);
                } else if (c == '(') {
                    Token token;
                    token.type = TOKEN_LPAREN;
                    AddToken(&tokenArray, token);
                } else if (c == ')') {
                    Token token;
                    token.type = TOKEN_RPAREN;
                    AddToken(&tokenArray, token);
                } else if (c == ',') {
                    Token token;
                    token.type = TOKEN_COMMA;
                    AddToken(&tokenArray, token);
                } else if (c == ';') {
                    Token token;
                    token.type = TOKEN_SEMICOL;
                    AddToken(&tokenArray, token);
                } else if (c == '!') {
                    state = 11;
                    ungetc(c, input);
                } else if (c == ' ') {
                    state = 0;
                } else if (c == '\t') {
                    state = 0;
                } else {
                    fprintf(stderr, "Chybný zápis - toto sem nepatří: %c\n", c);
                    exit(1);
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

                int wCapacity = 8;
                int wSize = 0;
                char* word;

                word = malloc(wCapacity * sizeof(char));

                if (word == NULL) {
                    fprintf(stderr, "Chyba při alokaci - word");
                    exit(1);
                }

                while (isalpha(c) || isdigit(c) || c == '_') {
                    if (wSize < wCapacity) {
                        word[wSize++] = c;
                    } else {
                        char* temp =
                            realloc(word, wCapacity * 2 * sizeof(char));
                        wCapacity *= 2;
                        if (temp == NULL) {
                            fprintf(stderr, "Chyba při alokaci - word");
                            exit(1);
                        }

                        word = temp;
                        word[wSize++] = c;
                    }
                    c = fgetc(input);
                }

                if (wSize < wCapacity) {
                    word[wSize] = '\0';
                } else {
                    char* temp = realloc(word, wCapacity * 2 * sizeof(char));
                    wCapacity *= 2;
                    if (temp == NULL) {
                        fprintf(stderr, "Chyba při alokaci - word");
                        exit(1);
                    }
                    word = temp;
                    word[wSize] = '\0';
                }

                if (wSize == 1 && word[0] == '_') {
                    fprintf(stderr, "Chybný zápis identifikátoru");
                    exit(1);
                }

                ungetc(c, input);

                Token token;
                token.type = TOKEN_IDENTIFIER;

                bool wasMatched = false;

                for (size_t i = 0; i < sizeof(kwTable) / sizeof(kwTable[0]);
                     i++) {
                    if (!strcmp(kwTable[i].keyword, word)) {
                        token.type = kwTable[i].type;

                        wasMatched = true;
                        free(word);

                        break;
                    }
                }

                if (!wasMatched) token.TokenData.string = word;

                AddToken(&tokenArray, token);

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

                size_t nCapacity = 8;
                size_t nSize = 0;
                char* num;

                num = malloc(nCapacity * sizeof(char));
                // while (isdigit(c) || c == '_' || c == 'e' || c == 'E' || c ==
                // '.' || c == 'd' || c == 'D') {
                while (isdigit(c)) {
                    if (nSize < nCapacity) {
                        num[nSize++] = c;
                    } else {
                        num = realloc(num, nCapacity * 2 * sizeof(char));
                        nCapacity *= 2;

                        if (num == NULL) {
                            fprintf(stderr, "Chyba při realokaci pole");
                            exit(1);
                        } else {
                            num[nSize++] = c;
                        }
                    }

                    c = fgetc(input);
                }

                if (nSize < nCapacity) {
                    num[nSize++] = '\0';
                } else {
                    num = realloc(num, nCapacity + sizeof(char));

                    if (num == NULL) {
                        fprintf(stderr, "Chyba při realokaci pole");
                        exit(1);
                    }

                    nCapacity += 1;
                    num[nSize++] = '\0';
                }

                int number = (int)strtol(num, NULL, 10);

                Token token;
                token.type = TOKEN_INT_LITERAL;
                token.TokenData.int_lit = number;

                AddToken(&tokenArray, token);

                ungetc(c, input);

                free(num);
                state = 0;
                break;
            }
            case 3: {
                size_t outCapacity = 3;
                size_t outSize = 0;
                char output[outCapacity];
                Token token;

                c = fgetc(input);

                if (c == '=') {
                    output[outSize++] = c;
                    token.type = TOKEN_EQL;
                } else {
                    token.type = TOKEN_ASSIGN;
                    ungetc(c, input);
                }

                output[outSize++] = '\0';
                token.TokenData.string = output;
                AddToken(&tokenArray, token);
                state = 0;
                break;
            }
            case 4: {
                Token token;
                token.type = TOKEN_PLUS;
                AddToken(&tokenArray, token);
                state = 0;
                break;
            }
            case 5: {
                Token token;
                token.type = TOKEN_MINUS;
                AddToken(&tokenArray, token);
                state = 0;
                break;
            }
            case 6: {
                Token token;
                token.type = TOKEN_MUL;
                AddToken(&tokenArray, token);
                state = 0;
                break;
            }
            case 7: {
                Token token;
                bool isOnMoreLines = false;

                c = fgetc(input);

                if (c == '/') {
                    while (c != '\n' && c != EOF) c = fgetc(input);
                    ungetc(c, input);

                } else if (c == '*') {
                    int counter = 1;

                    while (counter != 0) {
                        c = fgetc(input);
                        if (c == EOF) break;

                        if (c == '/') {
                            c = fgetc(input);
                            if (c == '*') {
                                counter++;
                            } else {
                                ungetc(c, input);
                            }
                        } else if (c == '*') {
                            c = fgetc(input);
                            if (c == '/') {
                                counter--;
                            } else {
                                ungetc(c, input);
                            }
                        } else if (c == '\n') {
                            isOnMoreLines = true;
                        }
                    }

                    if (counter > 0) {
                        fprintf(stderr, "Neukončený komentář\n");
                        exit(1);
                    }

                    if (isOnMoreLines) {
                        do {
                            c = fgetc(input);
                        } while (c == ' ' || c == '\t');

                        if (c != '\n' && c != EOF) {
                            fprintf(stderr,
                                    "Za víceřádkovým komentářem je kód!\n");
                            exit(1);
                        }
                        ungetc(c, input);
                    }

                } else {
                    ungetc(c, input);
                    token.type = TOKEN_DIV;
                    AddToken(&tokenArray, token);
                }

                state = 0;
                break;
            }
            case 8: {
                size_t outCapacity = 3;
                size_t outSize = 0;
                char output[outCapacity];
                Token token;

                output[outSize++] = c;

                c = fgetc(input);

                if (c == '=') {
                    output[outSize++] = c;
                    token.type = TOKEN_LSSREQL;
                } else {
                    token.type = TOKEN_LSSR;
                    ungetc(c, input);
                }
                output[outSize++] = '\0';
                token.TokenData.string = output;
                AddToken(&tokenArray, token);
                state = 0;
                break;
            }
            case 9: {
                size_t outCapacity = 3;
                size_t outSize = 0;
                char output[outCapacity];
                Token token;

                output[outSize++] = c;

                c = fgetc(input);

                if (c == '=') {
                    output[outSize++] = c;
                    token.type = TOKEN_GRTREQL;
                } else {
                    token.type = TOKEN_GRTR;
                    ungetc(c, input);
                }

                output[outSize++] = '\0';
                token.TokenData.string = output;
                AddToken(&tokenArray, token);
                state = 0;
                break;
            }
            //
            // stav při znaku '\n'
            //
            case 10: {
                int count = 0;
                while (c != EOF && c == ' ') {
                    count++;
                    c = fgetc(input);
                }

                if (c == '\n') {
                    state = 10;
                    break;
                }

                if (c == EOF) {
                    break;
                }

                // kontrola komentáře
                bool slash = false;
                bool isOnMoreLines = false;

                if (c == '/') {
                    c = fgetc(input);

                    if (c == '/') {
                        while (c != '\n' && c != EOF) c = fgetc(input);
                        state = 10;
                        break;

                    } else if (c == '*') {
                        int counter = 1;

                        while (counter != 0) {
                            c = fgetc(input);
                            if (c == EOF) break;

                            if (c == '/') {
                                c = fgetc(input);
                                if (c == '*') {
                                    counter++;
                                } else {
                                    ungetc(c, input);
                                }
                            } else if (c == '*') {
                                c = fgetc(input);
                                if (c == '/') {
                                    counter--;
                                } else {
                                    ungetc(c, input);
                                }
                            } else if (c == '\n') {
                                isOnMoreLines = true;
                            }
                        }

                        if (counter > 0) {
                            fprintf(stderr, "Neukončený komentář\n");
                            exit(1);
                        }

                        do {
                            c = fgetc(input);
                        } while (c == ' ' || c == '\t');

                        if (isOnMoreLines) {
                            if (c != '\n' && c != EOF) {
                                fprintf(stderr,
                                        "Za víceřádkovým komentářem je kód!\n");
                                exit(1);
                            }
                        }

                        if (c == '\n') {
                            state = 10;
                            break;
                        }

                        if (c == EOF) {
                            break;
                        }

                    } else {
                        slash = true;
                    }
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

                if (slash) {
                    Token token;
                    token.type = TOKEN_DIV;
                    AddToken(&tokenArray, token);
                }

                ungetc(c, input);

                state = 0;
                break;
            }
            case 11: {
                // TODO: zde jsem skončil - nefunguje
                Token token;

                c = fgetc(input);

                if (c == '=') {
                    token.type = TOKEN_NEQL;
                } else {
                    fprintf(stderr, "Chybný formát zápisu \"!\"\n");
                    exit(1);
                }

                AddToken(&tokenArray, token);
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
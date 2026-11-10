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
void createNewToken(TokenArray* tokenArray, enum TType type);

void createNewTokenWithString(TokenArray* tokenArray, enum TType type,
                              char string[]);
void createNewTokenWithInt(TokenArray* tokenArray, int number);
void createNewTokenWithDouble(TokenArray* tokenArray, double number);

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
                    ungetc(c, input);     // vrátí znak zpět do bufferu a
                                          // posune ukazatel zpět
                } else if (isdigit(c)) {  // cisla
                    state = 2;
                    ungetc(c, input);
                } else if (c == '=') {
                    ungetc(c, input);
                    state = 3;
                } else if (c == '+') {
                    createNewToken(&tokenArray, TOKEN_PLUS);
                } else if (c == '-') {
                    createNewToken(&tokenArray, TOKEN_MINUS);
                } else if (c == '*') {
                    createNewToken(&tokenArray, TOKEN_MUL);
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
                    createNewToken(&tokenArray, TOKEN_NEWLINE);
                    isStartOfNewLine = true;
                    state = 10;
                } else if (c == ':') {
                    createNewToken(&tokenArray, TOKEN_COLON);
                } else if (c == '(') {
                    createNewToken(&tokenArray, TOKEN_LPAREN);
                } else if (c == ')') {
                    createNewToken(&tokenArray, TOKEN_RPAREN);
                } else if (c == ',') {
                    createNewToken(&tokenArray, TOKEN_COMMA);
                } else if (c == ';') {
                    createNewToken(&tokenArray, TOKEN_SEMICOL);
                } else if (c == '!') {
                    state = 11;
                    ungetc(c, input);
                } else if (c == ' ') {
                    state = 0;
                } else if (c == '\t') {
                    state = 0;
                } else if (c == '"') {
                    ungetc(c, input);
                    state = 4;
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
                // jinak načítám do bufferu a až narazím na mezeru,
                // zkontroluju jestli to je identifikátor nebo tak a udělám
                // token na základě tabulky.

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

                bool wasMatched = false;

                for (size_t i = 0; i < sizeof(kwTable) / sizeof(kwTable[0]);
                     i++) {
                    if (!strcmp(kwTable[i].keyword, word)) {
                        createNewToken(&tokenArray, kwTable[i].type);
                        wasMatched = true;
                        free(word);
                        break;
                    }
                }

                if (!wasMatched)
                    createNewTokenWithString(&tokenArray, TOKEN_IDENTIFIER,
                                             word);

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
                // jinak načítám do bufferu a až narazím na mezeru,
                // zkontroluju jestli to je identifikátor nebo tak a udělám
                // token na základě tabulky.

                size_t nCapacity = 8;
                size_t nSize = 0;
                char* num;

                num = malloc(nCapacity * sizeof(char));
                // while (isdigit(c) || c == '_' || c == 'e' || c == 'E' ||
                // c ==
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

                createNewTokenWithInt(&tokenArray, number);

                ungetc(c, input);

                free(num);
                state = 0;
                break;
            }
            case 3: {
                c = fgetc(input);

                if (c == '=') {
                    createNewToken(&tokenArray, TOKEN_EQL);
                } else {
                    createNewToken(&tokenArray, TOKEN_ASSIGN);
                    ungetc(c, input);
                }

                state = 0;
                break;
            }
            case 4: {
                int wCapacity = 8;
                int wSize = 0;
                char* word;

                c = getc(input);  // přeskočení počáteční "
                word = malloc(wCapacity * sizeof(char));

                if (word == NULL) {
                    fprintf(stderr, "Chyba při alokaci - word");
                    exit(1);
                }

                // TODO: víceřádkový string

                if (c == '"') {
                    if ((c = getc(input)) == '"') {
                        printf("víceřádkový string\n");

                        int counter = 0;

                        while (counter < 3 && c != EOF) {
                            if (c == '"') {
                                counter++;
                                c = getc(input);
                                continue;
                            }
                            if (c != '"') counter = 0;

                            if (wSize < wCapacity) {
                                word[wSize++] = c;
                            } else {
                                word =
                                    realloc(word, wCapacity * 2 * sizeof(char));
                                wCapacity *= 2;

                                if (word == NULL) {
                                    fprintf(stderr,
                                            "Chyba při realokaci - word - "
                                            "víceřádkové řetězce");
                                    exit(1);
                                }
                            }

                            c = getc(input);
                        }

                        if (c == EOF && counter != 3) {
                            fprintf(stderr,
                                    "Chyba zápisu víceřádkového stringu");
                            exit(1);
                        } else {
                            createNewTokenWithString(
                                &tokenArray, TOKEN_STRING_LITERAL, word);
                            state = 0;
                            break;
                        }

                    } else {
                        createNewTokenWithString(&tokenArray,
                                                 TOKEN_STRING_LITERAL, "");

                        printf("tady ... %c\n", c);
                        state = 0;
                        break;
                    }
                } else {
                    while (c != '"') {
                        if (wSize < wCapacity) {
                            if (c == '\\') {
                                c = getc(input);

                                switch (c) {
                                    case 'n': {
                                        word[wSize++] = '\n';
                                        break;
                                    }
                                    case 't': {
                                        word[wSize++] = '\t';
                                        break;
                                    }
                                    case 'r': {
                                        word[wSize++] = '\r';
                                        break;
                                    }
                                    case '"': {
                                        word[wSize++] = '\"';
                                        break;
                                    }
                                    case '\\': {
                                        word[wSize++] = '\\';
                                        break;
                                    }
                                    default: {
                                        fprintf(stderr,
                                                "Chyba při zápisu stringu\n");
                                        free(word);
                                        exit(1);
                                    }
                                }
                            } else if (c == '\n') {
                                fprintf(stderr, "Chyba při zápisu stringu\n");
                                free(word);
                                exit(1);
                            } else if (c == EOF) {
                                fprintf(stderr, "Chyba při zápisu stringu\n");
                                free(word);
                                exit(1);
                            } else {
                                word[wSize++] = c;
                            }

                        } else {
                            word = realloc(word, wCapacity * 2 * sizeof(char));
                            wCapacity *= 2;

                            if (word == NULL) {
                                fprintf(stderr,
                                        "Chyba při realokaci - word - řetězce");
                                exit(1);
                            } else {
                                ungetc(c, input);
                            }
                        }
                        c = getc(input);
                    }

                    if (wSize < wCapacity) {
                        word[wSize++] = '\0';
                    } else {
                        word = realloc(word, wCapacity * 2 * sizeof(char));
                        wCapacity *= 2;
                        if (word == NULL) {
                            fprintf(stderr,
                                    "Chyba při realokaci - word - řetězce");
                            exit(1);
                        } else {
                            word[wSize++] = '\0';
                        }
                    }

                    createNewTokenWithString(&tokenArray, TOKEN_STRING_LITERAL,
                                             word);

                    state = 0;
                    break;
                }
            }

            case 7: {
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
                    createNewToken(&tokenArray, TOKEN_DIV);
                }

                state = 0;
                break;
            }
            case 8: {
                c = fgetc(input);

                if (c == '=') {
                    createNewToken(&tokenArray, TOKEN_LSSREQL);
                } else {
                    createNewToken(&tokenArray, TOKEN_LSSR);
                    ungetc(c, input);
                }
                state = 0;
                break;
            }
            case 9: {
                c = fgetc(input);

                if (c == '=') {
                    createNewToken(&tokenArray, TOKEN_GRTREQL);
                } else {
                    createNewToken(&tokenArray, TOKEN_GRTR);
                    ungetc(c, input);
                }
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

                if (c == EOF) break;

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

                        if (c == EOF) break;

                    } else {
                        slash = true;
                    }
                }

                if (IsEmpty(&stack) || count > Top(&stack).x) {
                    TData data;
                    data.x = count;
                    Push(&stack, data);

                    createNewToken(&tokenArray, TOKEN_INDENT);

                } else if (!IsEmpty(&stack) && count < Top(&stack).x) {
                    while (Top(&stack).x > count) {
                        Pop(&stack);
                        createNewToken(&tokenArray, TOKEN_DEDENT);
                    }

                    if (Top(&stack).x != count) {
                        fprintf(stderr, "Chyba v odsazení\n");
                        exit(1);
                    }
                }

                isStartOfNewLine = false;

                if (slash) createNewToken(&tokenArray, TOKEN_DIV);

                ungetc(c, input);

                state = 0;
                break;
            }
            case 11: {
                c = fgetc(input);

                if (c == '=') {
                    createNewToken(&tokenArray, TOKEN_NEQL);
                } else {
                    fprintf(stderr, "Chybný formát zápisu \"!\"\n");
                    exit(1);
                }

                state = 0;
                break;
            }
        }
    }

    if (!isStartOfNewLine) {
        createNewToken(&tokenArray, TOKEN_NEWLINE);
    }

    while (Top(&stack).x > 0) {
        Pop(&stack);
        createNewToken(&tokenArray, TOKEN_DEDENT);
    }

    createNewToken(&tokenArray, TOKEN_EOF);

    Pop(&stack);

    PrintTokenArray(&tokenArray);
    FreeTokenArray(&tokenArray);
}  // konec funkce readProgram

void createNewToken(TokenArray* tokenArray, enum TType type) {
    Token token;
    token.type = type;
    token.TokenData.string = NULL;
    AddToken(tokenArray, token);
}

void createNewTokenWithString(TokenArray* tokenArray, enum TType type,
                              char string[]) {
    Token token;
    token.type = type;
    token.TokenData.string = string;

    AddToken(tokenArray, token);
}

void createNewTokenWithInt(TokenArray* tokenArray, int number) {
    Token token;
    token.type = TOKEN_INT_LITERAL;
    token.TokenData.int_lit = number;
    AddToken(tokenArray, token);
}

void createNewTokenWithDouble(TokenArray* tokenArray, double number) {
    Token token;
    token.type = TOKEN_DOUBLE_LITERAL;
    token.TokenData.double_lit = number;
    AddToken(tokenArray, token);
}
#include "scanner.h"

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

void create_new_token(TokenArray* tokenArray, enum TType type);

void create_new_token_with_string(TokenArray* tokenArray, enum TType type,
                                  char string[]);
void create_new_token_with_int(TokenArray* tokenArray, int number);
void create_new_token_with_double(TokenArray* tokenArray, double number);

void readProgram(FILE* input) {
    int state = 10;
    int c;  // aktuální znak

    int parenCounter = 0;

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
                    create_new_token(&tokenArray, TOKEN_PLUS);
                } else if (c == '-') {
                    create_new_token(&tokenArray, TOKEN_MINUS);
                } else if (c == '*') {
                    create_new_token(&tokenArray, TOKEN_MUL);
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
                    if (parenCounter == 0) {
                        create_new_token(&tokenArray, TOKEN_NEWLINE);
                        isStartOfNewLine = true;
                        state = 10;
                    } else {
                        state = 6;
                    }

                } else if (c == ':') {
                    create_new_token(&tokenArray, TOKEN_COLON);
                } else if (c == '(') {
                    parenCounter++;
                    create_new_token(&tokenArray, TOKEN_LPAREN);
                } else if (c == ')') {
                    if (parenCounter > 0) {
                        parenCounter--;
                    }
                    create_new_token(&tokenArray, TOKEN_RPAREN);
                } else if (c == ',') {
                    create_new_token(&tokenArray, TOKEN_COMMA);
                } else if (c == ';') {
                    create_new_token(&tokenArray, TOKEN_SEMICOL);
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
                } else if (c == '.') {
                    ungetc(c, input);
                    state = 2;
                } else if (c == '@') {
                    state = 5;
                    ungetc(c, input);
                } else {
                    fprintf(stderr, "Chybný zápis - toto sem nepatří: %c\n", c);
                    exit(1);
                }

                break;
            case 1: {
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
                        create_new_token(&tokenArray, kwTable[i].type);
                        wasMatched = true;
                        free(word);
                        break;
                    }
                }

                if (!wasMatched)
                    create_new_token_with_string(&tokenArray, TOKEN_IDENTIFIER,
                                                 word);

                state = 0;
                break;
            }
            case 2: {
                size_t nCapacity = 8;
                size_t nSize = 0;
                char* num;

                char previousChar = c;

                bool isDouble = false;

                num = malloc(nCapacity * sizeof(char));

                if (num == NULL) {
                    fprintf(stderr, "Chyba alokace čísla");
                    exit(1);
                }

                // TODO: číslo začínající tečkou
                if (c == '.') {
                    c = getc(input);

                    if (isdigit(c)) {
                        isDouble = true;

                        num[nSize++] = '0';
                        num[nSize++] = '.';

                        while (isdigit(c) || c == '_') {
                            if (c == '_') {
                                if (nSize > 0 && previousChar != '_') {
                                    // "_" se nezapisují
                                } else {
                                    fprintf(stderr, "Chybný zápis _ v čísle\n");
                                    exit(1);
                                }
                            } else {
                                if (nSize < nCapacity) {
                                    num[nSize++] = c;

                                } else {
                                    num = realloc(num,
                                                  nCapacity * 2 * sizeof(char));
                                    nCapacity *= 2;

                                    if (num == NULL) {
                                        fprintf(stderr,
                                                "Chyba při realokaci pole\n");
                                        exit(1);
                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                            }

                            previousChar = c;
                            c = fgetc(input);
                        }

                        if (previousChar == '_') {
                            fprintf(stderr,
                                    "Podtržítko jako první znak za desetinnou "
                                    "tečkou\n");
                            exit(1);
                        }

                        if (c == 'e' || c == 'E') {
                            isDouble = true;

                            if (nSize < nCapacity) {
                                num[nSize++] = c;
                            } else {
                                num =
                                    realloc(num, nCapacity * 2 * sizeof(char));
                                nCapacity *= 2;

                                if (num == NULL) {
                                    fprintf(stderr,
                                            "Chyba při realokaci pole\n");
                                    exit(1);
                                } else {
                                    num[nSize++] = c;
                                }
                            }

                            c = getc(input);

                            if (c == '+' || c == '-') {
                                if (nSize < nCapacity) {
                                    num[nSize++] = c;
                                } else {
                                    num = realloc(num,
                                                  nCapacity * 2 * sizeof(char));
                                    nCapacity *= 2;

                                    if (num == NULL) {
                                        fprintf(stderr,
                                                "Chyba při realokaci pole\n");
                                        exit(1);
                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                                c = getc(input);
                            }

                            if (isdigit(c)) {
                                if (nSize < nCapacity) {
                                    num[nSize++] = c;
                                } else {
                                    num = realloc(num,
                                                  nCapacity * 2 * sizeof(char));
                                    nCapacity *= 2;

                                    if (num == NULL) {
                                        fprintf(stderr,
                                                "Chyba při realokaci pole\n");
                                        exit(1);
                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                            } else {
                                fprintf(stderr,
                                        "Chyba zapsání exponentu - za 'e' nic "
                                        "není\n");
                                exit(1);
                            }

                            c = getc(input);

                            while (isdigit(c) || c == '_') {
                                if (c == '_') {
                                    if (nSize > 0 && previousChar != '_') {
                                        // "_" se nezapisují
                                    } else {
                                        fprintf(stderr,
                                                "Chybný zápis _ v čísle");
                                        exit(1);
                                    }
                                } else {
                                    if (nSize < nCapacity) {
                                        num[nSize++] = c;

                                    } else {
                                        num = realloc(
                                            num, nCapacity * 2 * sizeof(char));
                                        nCapacity *= 2;

                                        if (num == NULL) {
                                            fprintf(stderr,
                                                    "Chyba při realokaci pole");
                                            exit(1);
                                        } else {
                                            num[nSize++] = c;
                                        }
                                    }
                                }

                                previousChar = c;
                                c = fgetc(input);
                            }
                            if (previousChar == '_') {
                                fprintf(
                                    stderr,
                                    "Podtržítko jako první znak za desetinnou "
                                    "tečkou\n");
                                exit(1);
                            }
                        }
                    }

                    if (nSize < nCapacity) {
                        num[nSize++] = '\0';
                    } else {
                        num = realloc(num, nCapacity + sizeof(char));

                        if (num == NULL) {
                            fprintf(stderr, "Chyba při realokaci pole\n");
                            exit(1);
                        }

                        nCapacity += 1;
                        num[nSize++] = '\0';
                    }

                    if (isDouble) {
                        if (c == 'd' || c == 'D') c = getc(input);
                        double number = strtod(num, NULL);
                        create_new_token_with_double(&tokenArray, number);
                    } else {
                        create_new_token(&tokenArray, TOKEN_DOT);
                    }
                    ungetc(c, input);
                    free(num);
                    state = 0;
                    break;
                }
                while (isdigit(c) || c == '_') {
                    if (c == '_') {
                        if (nSize > 0 && previousChar != '_') {
                            // "_" se nezapisují
                        } else {
                            fprintf(stderr, "Chybný zápis _ v čísle");
                            exit(1);
                        }
                    } else {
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
                    }

                    previousChar = c;
                    c = fgetc(input);
                }

                if (num[0] == '0' && nSize != 1) {
                    fprintf(stderr, "nula na začátku číslice\n");
                    exit(1);
                }

                if (previousChar == '_') {
                    fprintf(stderr, "podtžítko na konci\n");
                    exit(1);
                }

                if (c == 'e' || c == 'E') {
                    isDouble = true;

                    if (nSize < nCapacity) {
                        num[nSize++] = c;
                    } else {
                        num = realloc(num, nCapacity * 2 * sizeof(char));
                        nCapacity *= 2;

                        if (num == NULL) {
                            fprintf(stderr, "Chyba při realokaci pole\n");
                            exit(1);
                        } else {
                            num[nSize++] = c;
                        }
                    }

                    c = getc(input);

                    if (c == '+' || c == '-') {
                        if (nSize < nCapacity) {
                            num[nSize++] = c;
                        } else {
                            num = realloc(num, nCapacity * 2 * sizeof(char));
                            nCapacity *= 2;

                            if (num == NULL) {
                                fprintf(stderr, "Chyba při realokaci pole\n");
                                exit(1);
                            } else {
                                num[nSize++] = c;
                            }
                        }
                        c = getc(input);
                    }

                    if (isdigit(c)) {
                        if (nSize < nCapacity) {
                            num[nSize++] = c;
                        } else {
                            num = realloc(num, nCapacity * 2 * sizeof(char));
                            nCapacity *= 2;

                            if (num == NULL) {
                                fprintf(stderr, "Chyba při realokaci pole\n");
                                exit(1);
                            } else {
                                num[nSize++] = c;
                            }
                        }
                    } else {
                        fprintf(stderr,
                                "Chyba zapsání exponentu - za 'e' nic není\n");
                        exit(1);
                    }

                    c = getc(input);

                    while (isdigit(c) || c == '_') {
                        if (c == '_') {
                            if (nSize > 0 && previousChar != '_') {
                                // "_" se nezapisují
                            } else {
                                fprintf(stderr, "Chybný zápis _ v čísle");
                                exit(1);
                            }
                        } else {
                            if (nSize < nCapacity) {
                                num[nSize++] = c;

                            } else {
                                num =
                                    realloc(num, nCapacity * 2 * sizeof(char));
                                nCapacity *= 2;

                                if (num == NULL) {
                                    fprintf(stderr, "Chyba při realokaci pole");
                                    exit(1);
                                } else {
                                    num[nSize++] = c;
                                }
                            }
                        }

                        previousChar = c;
                        c = fgetc(input);
                    }

                    if (previousChar == '_') {
                        fprintf(stderr,
                                "Podtržítko jako první znak za desetinnou "
                                "tečkou\n");
                        exit(1);
                    }

                } else if (c == '.') {
                    previousChar = c;
                    c = getc(input);

                    if (isdigit(c)) {
                        isDouble = true;

                        if (nSize < nCapacity) {
                            num[nSize++] = previousChar;

                        } else {
                            num = realloc(num, nCapacity * 2 * sizeof(char));
                            nCapacity *= 2;

                            if (num == NULL) {
                                fprintf(stderr, "Chyba při realokaci pole\n");
                                exit(1);
                            } else {
                                num[nSize++] = previousChar;
                            }
                        }

                        while (isdigit(c) || c == '_') {
                            if (c == '_') {
                                if (nSize > 0 && previousChar != '_') {
                                    // "_" se nezapisují
                                } else {
                                    fprintf(stderr, "Chybný zápis _ v čísle\n");
                                    exit(1);
                                }
                            } else {
                                if (nSize < nCapacity) {
                                    num[nSize++] = c;

                                } else {
                                    num = realloc(num,
                                                  nCapacity * 2 * sizeof(char));
                                    nCapacity *= 2;

                                    if (num == NULL) {
                                        fprintf(stderr,
                                                "Chyba při realokaci pole\n");
                                        exit(1);
                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                            }

                            previousChar = c;
                            c = fgetc(input);
                        }

                        if (previousChar == '_') {
                            fprintf(stderr,
                                    "Podtržítko jako první znak za desetinnou "
                                    "tečkou\n");
                            exit(1);
                        }

                        if (c == 'e' || c == 'E') {
                            isDouble = true;

                            if (nSize < nCapacity) {
                                num[nSize++] = c;
                            } else {
                                num =
                                    realloc(num, nCapacity * 2 * sizeof(char));
                                nCapacity *= 2;

                                if (num == NULL) {
                                    fprintf(stderr,
                                            "Chyba při realokaci pole\n");
                                    exit(1);
                                } else {
                                    num[nSize++] = c;
                                }
                            }

                            c = getc(input);

                            if (c == '+' || c == '-') {
                                if (nSize < nCapacity) {
                                    num[nSize++] = c;
                                } else {
                                    num = realloc(num,
                                                  nCapacity * 2 * sizeof(char));
                                    nCapacity *= 2;

                                    if (num == NULL) {
                                        fprintf(stderr,
                                                "Chyba při realokaci pole\n");
                                        exit(1);
                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                                c = getc(input);
                            }

                            if (isdigit(c)) {
                                if (nSize < nCapacity) {
                                    num[nSize++] = c;
                                } else {
                                    num = realloc(num,
                                                  nCapacity * 2 * sizeof(char));
                                    nCapacity *= 2;

                                    if (num == NULL) {
                                        fprintf(stderr,
                                                "Chyba při realokaci pole\n");
                                        exit(1);
                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                            } else {
                                fprintf(stderr,
                                        "Chyba zapsání exponentu - za 'e' nic "
                                        "není\n");
                                exit(1);
                            }

                            c = getc(input);

                            while (isdigit(c) || c == '_') {
                                if (c == '_') {
                                    if (nSize > 0 && previousChar != '_') {
                                        // "_" se nezapisují
                                    } else {
                                        fprintf(stderr,
                                                "Chybný zápis _ v čísle");
                                        exit(1);
                                    }
                                } else {
                                    if (nSize < nCapacity) {
                                        num[nSize++] = c;

                                    } else {
                                        num = realloc(
                                            num, nCapacity * 2 * sizeof(char));
                                        nCapacity *= 2;

                                        if (num == NULL) {
                                            fprintf(stderr,
                                                    "Chyba při realokaci pole");
                                            exit(1);
                                        } else {
                                            num[nSize++] = c;
                                        }
                                    }
                                }

                                previousChar = c;
                                c = fgetc(input);
                            }
                            if (previousChar == '_') {
                                fprintf(
                                    stderr,
                                    "Podtržítko jako první znak za desetinnou "
                                    "tečkou\n");
                                exit(1);
                            }
                        }

                    } else {
                        if (c == '_') {
                            fprintf(stderr,
                                    "Podtržítko jako první znak za desetinnou "
                                    "tečkou\n");
                            exit(1);
                        }

                        if (nSize < nCapacity) {
                            num[nSize++] = '\0';
                        } else {
                            num = realloc(num, nCapacity + sizeof(char));

                            if (num == NULL) {
                                fprintf(stderr, "Chyba při realokaci pole\n");
                                exit(1);
                            }

                            nCapacity += 1;
                            num[nSize++] = '\0';
                        }

                        int number = (int)strtol(num, NULL, 10);
                        create_new_token_with_int(&tokenArray, number);
                        create_new_token(&tokenArray, TOKEN_DOT);
                        ungetc(c, input);
                        state = 0;
                        free(num);
                        break;
                    }
                }

                if (c == '_') {
                    fprintf(
                        stderr,
                        "Podtržítko jako první znak za desetinnou tečkou\n");
                    exit(1);
                }

                if (nSize < nCapacity) {
                    num[nSize++] = '\0';
                } else {
                    num = realloc(num, nCapacity + sizeof(char));

                    if (num == NULL) {
                        fprintf(stderr, "Chyba při realokaci pole\n");
                        exit(1);
                    }

                    nCapacity += 1;
                    num[nSize++] = '\0';
                }

                if (!isDouble) {
                    if (c == 'd' || c == 'D') {
                        fprintf(
                            stderr,
                            "Chyba - d/D na konci čísla co není typu Double\n");
                        exit(1);
                    }

                    int number = (int)strtol(num, NULL, 10);
                    create_new_token_with_int(&tokenArray, number);
                } else {
                    if (c == 'd' || c == 'D') c = getc(input);
                    double number = strtod(num, NULL);
                    create_new_token_with_double(&tokenArray, number);
                }

                ungetc(c, input);

                free(num);
                state = 0;
                break;
            }
            case 3: {
                c = fgetc(input);

                if (c == '=') {
                    create_new_token(&tokenArray, TOKEN_EQL);
                } else {
                    create_new_token(&tokenArray, TOKEN_ASSIGN);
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
                    fprintf(stderr, "Chyba při alokaci - word\n");
                    exit(1);
                }

                if (c == '"') {
                    if ((c = getc(input)) == '"') {
                        int counter = 0;
                        c = getc(input);

                        while (counter < 3 && c != EOF) {
                            if (c == '"') {
                                counter++;
                                c = getc(input);
                                continue;
                            } else {
                                if (counter == 1) {
                                    if (wSize < wCapacity) {
                                        word[wSize++] = '"';
                                    } else {
                                        word = realloc(
                                            word, wCapacity * 2 * sizeof(char));
                                        wCapacity *= 2;

                                        if (word == NULL) {
                                            fprintf(stderr,
                                                    "Chyba při realokaci - "
                                                    "word - "
                                                    "víceřádkové řetězce\n");
                                            exit(1);
                                        } else {
                                            word[wSize++] = '"';
                                        }
                                    }
                                } else if (counter == 2) {
                                    if (wSize + 2 < wCapacity) {
                                        word[wSize++] = '"';
                                        word[wSize++] = '"';
                                    } else {
                                        word = realloc(
                                            word, wCapacity * 2 * sizeof(char));
                                        wCapacity *= 2;

                                        if (word == NULL) {
                                            fprintf(stderr,
                                                    "Chyba při realokaci - "
                                                    "word - "
                                                    "víceřádkové řetězce\n");
                                            exit(1);
                                        } else {
                                            word[wSize++] = '"';
                                            word[wSize++] = '"';
                                        }
                                    }
                                }
                                counter = 0;
                            }

                            if (wSize < wCapacity) {
                                word[wSize++] = c;
                            } else {
                                word =
                                    realloc(word, wCapacity * 2 * sizeof(char));
                                wCapacity *= 2;

                                if (word == NULL) {
                                    fprintf(stderr,
                                            "Chyba při realokaci - word - "
                                            "víceřádkové řetězce\n");
                                    exit(1);
                                } else {
                                    word[wSize++] = c;
                                }
                            }

                            c = getc(input);
                        }

                        if (c == EOF && counter != 3) {
                            fprintf(stderr,
                                    "Chyba zápisu víceřádkového stringu\n");
                            exit(1);
                        } else {
                            if (wSize < wCapacity) {
                                word[wSize++] = '\0';
                            } else {
                                word =
                                    realloc(word, wCapacity * 2 * sizeof(char));
                                wCapacity *= 2;

                                if (word == NULL) {
                                    fprintf(stderr,
                                            "Chyba při realokaci - word - "
                                            "víceřádkové řetězce\n");
                                    exit(1);
                                } else {
                                    word[wSize++] = '\0';
                                }
                            }

                            create_new_token_with_string(
                                &tokenArray, TOKEN_STRING_LITERAL, word);
                            ungetc(c, input);
                            state = 0;
                            break;
                        }
                    } else {
                        word[0] = '\0';
                        create_new_token_with_string(
                            &tokenArray, TOKEN_STRING_LITERAL, word);
                        ungetc(c, input);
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

                    create_new_token_with_string(&tokenArray,
                                                 TOKEN_STRING_LITERAL, word);

                    state = 0;
                    break;
                }
            }
            case 5: {
                int wCapacity = 8;
                int wSize = 0;
                char* word;

                c = getc(input);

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
                    c = getc(input);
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

                if (!strcmp(word, "main")) {
                    state = 0;
                    ungetc(c, input);
                    free(word);
                    create_new_token(&tokenArray, TOKEN_MAIN);

                } else {
                    free(word);
                    fprintf(stderr,
                            "Chybný zápis - po @ nenásleduje \"main\"\n");
                    exit(1);
                }

                break;
            }
            case 6: {
                int counter = 0;

                while (c != EOF && c == ' ') {
                    counter++;
                    c = fgetc(input);
                }

                if (c == EOF) break;
                if (c == '\n') break;

                if (Top(&stack).x >= counter) {
                    fprintf(stderr, "Chyba odsazení u víceřádkového výrazu");
                    exit(1);
                } 

                ungetc(c, input);
                state = 0;

                break;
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
                    create_new_token(&tokenArray, TOKEN_DIV);
                }

                state = 0;
                break;
            }
            case 8: {
                c = fgetc(input);

                if (c == '=') {
                    create_new_token(&tokenArray, TOKEN_LSSREQL);
                } else {
                    create_new_token(&tokenArray, TOKEN_LSSR);
                    ungetc(c, input);
                }
                state = 0;
                break;
            }
            case 9: {
                c = fgetc(input);

                if (c == '=') {
                    create_new_token(&tokenArray, TOKEN_GRTREQL);
                } else {
                    create_new_token(&tokenArray, TOKEN_GRTR);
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
                bool hasTab = false;

                while (c != EOF && (c == ' ' || c == '\t')) {
                    if (c == '\t') {
                        hasTab = true;
                    } else {
                        count++;
                    }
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

                if (hasTab) {
                    fprintf(stderr, "Tabulátor na začátku řádku\n");
                    exit(1);
                }

                if (IsEmpty(&stack) || count > Top(&stack).x) {
                    TData data;
                    data.x = count;
                    Push(&stack, data);

                    create_new_token(&tokenArray, TOKEN_INDENT);

                } else if (!IsEmpty(&stack) && count < Top(&stack).x) {
                    while (Top(&stack).x > count) {
                        Pop(&stack);
                        create_new_token(&tokenArray, TOKEN_DEDENT);
                    }

                    if (Top(&stack).x != count) {
                        fprintf(stderr, "Chyba v odsazení\n");
                        exit(1);
                    }
                }

                isStartOfNewLine = false;

                if (slash) create_new_token(&tokenArray, TOKEN_DIV);

                ungetc(c, input);

                state = 0;
                break;
            }
            case 11: {
                c = fgetc(input);

                if (c == '=') {
                    create_new_token(&tokenArray, TOKEN_NEQL);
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
        create_new_token(&tokenArray, TOKEN_NEWLINE);
    }

    while (Top(&stack).x > 0) {
        Pop(&stack);
        create_new_token(&tokenArray, TOKEN_DEDENT);
    }

    create_new_token(&tokenArray, TOKEN_EOF);

    Pop(&stack);

    PrintTokenArray(&tokenArray);
    FreeTokenArray(&tokenArray);
}  // konec funkce readProgram

void create_new_token(TokenArray* tokenArray, enum TType type) {
    Token token;
    token.type = type;
    token.TokenData.string = NULL;
    AddToken(tokenArray, token);
}

void create_new_token_with_string(TokenArray* tokenArray, enum TType type,
                                  char string[]) {
    Token token;
    token.type = type;
    token.TokenData.string = string;

    AddToken(tokenArray, token);
}

void create_new_token_with_int(TokenArray* tokenArray, int number) {
    Token token;
    token.type = TOKEN_INT_LITERAL;
    token.TokenData.int_lit = number;
    AddToken(tokenArray, token);
}

void create_new_token_with_double(TokenArray* tokenArray, double number) {
    Token token;
    token.type = TOKEN_DOUBLE_LITERAL;
    token.TokenData.double_lit = number;
    AddToken(tokenArray, token);
}
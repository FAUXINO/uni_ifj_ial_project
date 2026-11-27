/**
 * @file scanner.c
 * @brief Hlavní soubor lexeru, stavový automat a práce se vstupním souborem
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#include "scanner.h"

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "error.h"
#include "token.h"
#include "token_array.h"
#include "zasobnik.h"

/** @brief Počáteční velikost bufferu pro čtený lexém. */
#define INITIAL_BUFFER_SIZE 8

/** @brief Násobek zvětšení bufferu při zaplnění. */
#define GROWTH_MUL 2

/** @brief Počet uvozovek ohraničujících víceřádkový řetězec. */
#define MULTILINE_SIZE 3


/** @brief Dvojice klíčové slovo a odpovídající typ tokenu. */
typedef struct {
    const char* keyword;
    enum TType type;
} Keyword;

// AI (Claude): Vytvoření výčtového typu dle vzoru
// Prompt: Vytvoř enum typů automatu ve formátu například STATE_START.
/** @brief Stavy konečného automatu lexeru. */
typedef enum {
    STATE_START,         /**< Rozhodnutí podle prvního znaku lexému. */
    STATE_IDENTIFIER,    /**< Identifikátor nebo klíčové slovo. */
    STATE_NUMBER,        /**< Číselný literál nebo tečka. */
    STATE_ASSIGN,        /**< = nebo ==. */
    STATE_STRING,        /**< Řetězcový literál. */
    STATE_MAIN,          /**< @main. */
    STATE_CONTINUATION,  /**< Pokračovací řádek uvnitř závorek. */
    STATE_SLASH,         /**< Dělení nebo komentář. */
    STATE_LESS,          /**< < nebo <=. */
    STATE_GREATER,       /**< > nebo >=. */
    STATE_LINE_START,    /**< Začátek řádku, zpracování odsazení. */
    STATE_NOT,           /**< ! nebo !=. */
    STATE_AND,           /**< &&. */
    STATE_OR             /**< ||. */
} ScannerState;

// AI (Claude): Vytvoření statického pole klíčových slov
// Prompt: Doplň mi do tohoto pole všechna klíčová slova z enum typu tokenu za
// pomoci Keyword structu ve stylu {"def", TOKEN_DEF}
/** @brief Tabulka klíčových slov. */
static const Keyword kwTable[] = {
    {"def", TOKEN_DEF},        {"do", TOKEN_DO},
    {"else", TOKEN_ELSE},      {"if", TOKEN_IF},
    {"import", TOKEN_IMPORT},  {"return", TOKEN_RETURN},
    {"then", TOKEN_THEN},      {"val", TOKEN_VAL},
    {"var", TOKEN_VAR},        {"while", TOKEN_WHILE},
    {"Int", TOKEN_INT},        {"Double", TOKEN_DOUBLE},
    {"String", TOKEN_STRING},  {"Unit", TOKEN_UNIT},
    {"true", TOKEN_TRUE},      {"false", TOKEN_FALSE},
    {"Boolean", TOKEN_BOOLEAN}};

void create_new_token(TokenArray* tokenArray, enum TType type);

void create_new_token_with_string(TokenArray* tokenArray, enum TType type,
                                  char string[]);
void create_new_token_with_int(TokenArray* tokenArray, int number);
void create_new_token_with_double(TokenArray* tokenArray, double number);

int read_char(FILE* input);
void unread_char(int c, FILE* input);

static int actualLine = 1; /**< Aktuální řádek. */
static int actualColumn = 0; /**< Aktuální sloupec. */
static int prevLastColumn; /**< Poslední sloupec předchozího řádku. */

static int tokenLine; /**< Řádek začátku aktuálního lexému. */
static int tokenColumn; /**< Sloupec začátku aktuálního lexému. */

/**
 * @brief Přidá znak na konec dynamického pole, při zaplnění ho zvětší.
 * @param array Ukazatel na buffer.
 * @param size Ukazatel na počet znaků v bufferu.
 * @param capacity Ukazatel na kapacitu bufferu.
 * @param c Přidávaný znak.
 */
static void add_char(char** array, size_t* size, size_t* capacity,
                        char c) {
    if (*size >= *capacity) {
        char* temp = realloc(*array, *capacity * GROWTH_MUL * sizeof(char));
        if (temp == NULL) {
            free(*array);
            error_exit(ERR_INTERNAL, actualLine, "Chyba při realokaci");
        }
        *array = temp;
        *capacity *= GROWTH_MUL;
    }
    (*array)[(*size)++] = c;
}

TokenArray scan_tokens(FILE* input) {
    ScannerState state = STATE_LINE_START;
    int c;  // aktuální znak

    int parenCounter = 0;

    bool isStartOfNewLine = true;

    TStack stack;
    init_stack(&stack);
    TData tdata;
    tdata.x = 0;
    push(&stack, tdata);

    TokenArray tokenArray;
    init_token_array(&tokenArray);

    while ((c = read_char(input)) != EOF) {
        switch (state) {
            case STATE_START: // počáteční stav

                tokenLine = actualLine;
                tokenColumn = actualColumn;

                if (isalpha(c) || c == '_') {  // mala,velka pismen a _
                    state = STATE_IDENTIFIER;
                    unread_char(c, input);  // vrátí znak zpět do bufferu a
                                            // posune ukazatel zpět
                } else if (isdigit(c)) {    // cisla
                    state = STATE_NUMBER;
                    unread_char(c, input);
                } else if (c == '=') {
                    unread_char(c, input);
                    state = STATE_ASSIGN;
                } else if (c == '+') {
                    create_new_token(&tokenArray, TOKEN_PLUS);
                } else if (c == '-') {
                    create_new_token(&tokenArray, TOKEN_MINUS);
                } else if (c == '*') {
                    create_new_token(&tokenArray, TOKEN_MUL);
                } else if (c == '/') {
                    state = STATE_SLASH;
                    unread_char(c, input);
                } else if (c == '<') {
                    state = STATE_LESS;
                    unread_char(c, input);
                } else if (c == '>') {
                    state = STATE_GREATER;
                    unread_char(c, input);
                } else if (c == '\n') {
                    if (parenCounter == 0) {
                        create_new_token(&tokenArray, TOKEN_NEWLINE);
                        isStartOfNewLine = true;
                        state = STATE_LINE_START;
                    } else {
                        state = STATE_CONTINUATION;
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
                    state = STATE_NOT;
                    unread_char(c, input);
                } else if (c == ' ') {
                    state = STATE_START;
                } else if (c == '\t') {
                    state = STATE_START;
                } else if (c == '"') {
                    unread_char(c, input);
                    state = STATE_STRING;
                } else if (c == '.') {
                    unread_char(c, input);
                    state = STATE_NUMBER;
                } else if (c == '@') {
                    state = STATE_MAIN;
                    unread_char(c, input);
                } else if (c == '&') {
                    state = STATE_AND;
                    unread_char(c, input);
                } else if (c == '|') {
                    state = STATE_OR;
                    unread_char(c, input);
                } else {
                    error_exit(ERR_LEX, actualLine, "Neznámý znak");
                }

                break;
            case STATE_IDENTIFIER: { // identifikátor nebo klíčové slovo
                int wCapacity = INITIAL_BUFFER_SIZE;
                int wSize = 0;
                char* word;

                word = malloc(wCapacity * sizeof(char));

                if (word == NULL) {
                    error_exit(ERR_INTERNAL, actualLine, "Chyba při alokaci");
                }

                while (isalpha(c) || isdigit(c) || c == '_') {
                    if (wSize < wCapacity) {
                        word[wSize++] = c;
                    } else {
                        char* temp =
                            realloc(word, wCapacity * GROWTH_MUL * sizeof(char));
                        wCapacity *= GROWTH_MUL;
                        if (temp == NULL) {
                            error_exit(ERR_INTERNAL, actualLine,
                                       "Chyba při realokaci");
                        }

                        word = temp;
                        word[wSize++] = c;
                    }
                    c = read_char(input);
                }

                if (wSize < wCapacity) {
                    word[wSize] = '\0';
                } else {
                    char* temp = realloc(word, wCapacity * GROWTH_MUL * sizeof(char));
                    wCapacity *= GROWTH_MUL;
                    if (temp == NULL) {
                        error_exit(ERR_INTERNAL, actualLine,
                                   "Chyba při alokaci");
                    }
                    word = temp;
                    word[wSize] = '\0';
                }

                if (wSize == 1 && word[0] == '_') {
                    error_exit(ERR_SYNTAX, actualLine,
                               "Samotné _ není platný identifikátor");
                }

                unread_char(c, input);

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

                state = STATE_START;
                break;
            }
            case STATE_NUMBER: { // číslo nebo samostatná tečka
                size_t wCapacity = INITIAL_BUFFER_SIZE;
                size_t nSize = 0;
                char* num;

                char previousChar = c;

                bool isDouble = false;

                num = malloc(wCapacity * sizeof(char));

                if (num == NULL) {
                    error_exit(ERR_INTERNAL, actualLine, "Chyba při alokaci");
                }

                if (c == '.') { // číslo začínající tečkou nebo samostatná tečka
                    c = read_char(input);

                    if (isdigit(c)) {
                        isDouble = true;

                        num[nSize++] = '0';
                        num[nSize++] = '.';

                        while (isdigit(c) || c == '_') {
                            if (c == '_') {
                                if (nSize > 0 && previousChar != '_') {
                                    // "_" se nezapisují
                                } else {
                                    error_exit(ERR_LEX, actualLine,
                                               "Chybný zápis _ v čísle");
                                }
                            } else {
                                if (nSize < wCapacity) {
                                    num[nSize++] = c;

                                } else {
                                    num = realloc(num,
                                                  wCapacity * GROWTH_MUL * sizeof(char));
                                    wCapacity *= GROWTH_MUL;

                                    if (num == NULL) {
                                        error_exit(ERR_INTERNAL, actualLine,
                                                   "Chyba při realokaci");
                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                            }

                            previousChar = c;
                            c = read_char(input);
                        }

                        if (previousChar == '_') {
                            error_exit(
                                ERR_LEX, actualLine,
                                "Podtržítko na konci čísla");
                        }

                        if (c == 'e' || c == 'E') { // exponent
                            isDouble = true;

                            if (nSize < wCapacity) {
                                num[nSize++] = c;
                            } else {
                                num =
                                    realloc(num, wCapacity * GROWTH_MUL * sizeof(char));
                                wCapacity *= GROWTH_MUL;

                                if (num == NULL) {
                                    error_exit(ERR_INTERNAL, actualLine,
                                               "Chyba při realokaci");
                                } else {
                                    num[nSize++] = c;
                                }
                            }

                            c = read_char(input);

                            if (c == '+' || c == '-') {
                                if (nSize < wCapacity) {
                                    num[nSize++] = c;
                                } else {
                                    num = realloc(num,
                                                  wCapacity * GROWTH_MUL * sizeof(char));
                                    wCapacity *= GROWTH_MUL;

                                    if (num == NULL) {
                                        error_exit(ERR_INTERNAL, actualLine,
                                                   "Chyba při realokaci");
                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                                c = read_char(input);
                            }

                            if (isdigit(c)) {
                                if (nSize < wCapacity) {
                                    num[nSize++] = c;
                                } else {
                                    num = realloc(num,
                                                  wCapacity * GROWTH_MUL * sizeof(char));
                                    wCapacity *= GROWTH_MUL;

                                    if (num == NULL) {
                                        error_exit(ERR_INTERNAL, actualLine,
                                                   "Chyba při realokaci");
                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                            } else {
                                error_exit(ERR_LEX, actualLine,
                                           "Chybné zapsání exponentu - za 'e' "
                                           "nic není");
                            }

                            c = read_char(input);

                            while (isdigit(c) || c == '_') {
                                if (c == '_') {
                                    if (nSize > 0 && previousChar != '_') {
                                        // "_" se nezapisují
                                    } else {
                                        error_exit(ERR_LEX, actualLine,
                                                   "Chybný zápis _ v čísle");
                                    }
                                } else {
                                    if (nSize < wCapacity) {
                                        num[nSize++] = c;

                                    } else {
                                        num = realloc(
                                            num, wCapacity * GROWTH_MUL * sizeof(char));
                                        wCapacity *= GROWTH_MUL;

                                        if (num == NULL) {
                                            error_exit(ERR_INTERNAL, actualLine,
                                                       "Chyba při realokaci");
                                        } else {
                                            num[nSize++] = c;
                                        }
                                    }
                                }

                                previousChar = c;
                                c = read_char(input);
                            }
                            if (previousChar == '_') {
                                error_exit(
                                    ERR_LEX, actualLine,
                                    "Podtržítko na konci čísla");
                            }
                        }
                    }

                    if (nSize < wCapacity) {
                        num[nSize++] = '\0';
                    } else {
                        num = realloc(num, wCapacity + sizeof(char));

                        if (num == NULL) {
                            error_exit(ERR_INTERNAL, actualLine,
                                       "Chyba při realokaci");
                        }

                        wCapacity += 1;
                        num[nSize++] = '\0';
                    }

                    if (isDouble) {
                        if (c == 'd' || c == 'D') c = read_char(input);
                        double number = strtod(num, NULL);
                        create_new_token_with_double(&tokenArray, number);
                    } else {
                        create_new_token(&tokenArray, TOKEN_DOT);
                    }
                    unread_char(c, input);
                    free(num);
                    state = STATE_START;
                    break;
                }
                while (isdigit(c) || c == '_') {
                    if (c == '_') {
                        if (nSize > 0 && previousChar != '_') {
                            // "_" se nezapisují
                        } else {
                            error_exit(ERR_LEX, actualLine,
                                       "Chybný zápis _ v čísle");
                        }
                    } else {
                        if (nSize < wCapacity) {
                            num[nSize++] = c;

                        } else {
                            num = realloc(num, wCapacity * GROWTH_MUL * sizeof(char));
                            wCapacity *= GROWTH_MUL;

                            if (num == NULL) {
                                error_exit(ERR_INTERNAL, actualLine,
                                           "Chyba při realokaci");
                            } else {
                                num[nSize++] = c;
                            }
                        }
                    }

                    previousChar = c;
                    c = read_char(input);
                }

                if (num[0] == '0' && nSize != 1) {
                    error_exit(ERR_LEX, actualLine, "Nula na začátku číslice");
                }

                if (previousChar == '_') {
                    error_exit(ERR_LEX, actualLine,
                               "Podtržítko jako poslední znak číslice");
                }

                if (c == 'e' || c == 'E') { // exponent
                    isDouble = true;

                    if (nSize < wCapacity) {
                        num[nSize++] = c;
                    } else {
                        num = realloc(num, wCapacity * GROWTH_MUL * sizeof(char));
                        wCapacity *= GROWTH_MUL;

                        if (num == NULL) {
                            error_exit(ERR_INTERNAL, actualLine,
                                       "Chyba při realokaci");

                        } else {
                            num[nSize++] = c;
                        }
                    }

                    c = read_char(input);

                    if (c == '+' || c == '-') {
                        if (nSize < wCapacity) {
                            num[nSize++] = c;
                        } else {
                            num = realloc(num, wCapacity * GROWTH_MUL * sizeof(char));
                            wCapacity *= GROWTH_MUL;

                            if (num == NULL) {
                                error_exit(ERR_INTERNAL, actualLine,
                                           "Chyba při realokaci");

                            } else {
                                num[nSize++] = c;
                            }
                        }
                        c = read_char(input);
                    }

                    if (isdigit(c)) {
                        if (nSize < wCapacity) {
                            num[nSize++] = c;
                        } else {
                            num = realloc(num, wCapacity * GROWTH_MUL * sizeof(char));
                            wCapacity *= GROWTH_MUL;

                            if (num == NULL) {
                                error_exit(ERR_INTERNAL, actualLine,
                                           "Chyba při realokaci");

                            } else {
                                num[nSize++] = c;
                            }
                        }
                    } else {
                        error_exit(
                            ERR_LEX, actualLine,
                            "Chybné zapsání epxponentu - za 'e' nic není");
                    }

                    c = read_char(input);

                    while (isdigit(c) || c == '_') {
                        if (c == '_') {
                            if (nSize > 0 && previousChar != '_') {
                                // "_" se nezapisují
                            } else {
                                error_exit(ERR_LEX, actualLine,
                                           "Chybný zápis _ v čísle");
                            }
                        } else {
                            if (nSize < wCapacity) {
                                num[nSize++] = c;

                            } else {
                                num =
                                    realloc(num, wCapacity * GROWTH_MUL * sizeof(char));
                                wCapacity *= GROWTH_MUL;

                                if (num == NULL) {
                                    error_exit(ERR_INTERNAL, actualLine,
                                               "Chyba při realokaci");

                                } else {
                                    num[nSize++] = c;
                                }
                            }
                        }

                        previousChar = c;
                        c = read_char(input);
                    }

                    if (previousChar == '_') {
                        error_exit(ERR_LEX, actualLine,
                                   "Podtržítko na konci čísla");
                    }

                } else if (c == '.') { 
                    previousChar = c;
                    c = read_char(input);

                    if (isdigit(c)) {
                        isDouble = true;

                        if (nSize < wCapacity) {
                            num[nSize++] = previousChar;

                        } else {
                            num = realloc(num, wCapacity * GROWTH_MUL * sizeof(char));
                            wCapacity *= GROWTH_MUL;

                            if (num == NULL) {
                                error_exit(ERR_INTERNAL, actualLine,
                                           "Chyba při realokaci");

                            } else {
                                num[nSize++] = previousChar;
                            }
                        }

                        while (isdigit(c) || c == '_') {
                            if (c == '_') {
                                if (nSize > 0 && previousChar != '_') {
                                    // "_" se nezapisují
                                } else {
                                    error_exit(ERR_LEX, actualLine,
                                               "Chybný zápis _ v čísle");
                                }
                            } else {
                                if (nSize < wCapacity) {
                                    num[nSize++] = c;

                                } else {
                                    num = realloc(num,
                                                  wCapacity * GROWTH_MUL * sizeof(char));
                                    wCapacity *= GROWTH_MUL;

                                    if (num == NULL) {
                                        error_exit(ERR_INTERNAL, actualLine,
                                                   "Chyba při realokaci");

                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                            }

                            previousChar = c;
                            c = read_char(input);
                        }

                        if (previousChar == '_') {
                            error_exit(
                                ERR_LEX, actualLine,
                                "Podtržítko na konci čísla");
                        }

                        if (c == 'e' || c == 'E') { // exponent
                            isDouble = true;

                            if (nSize < wCapacity) {
                                num[nSize++] = c;
                            } else {
                                num =
                                    realloc(num, wCapacity * GROWTH_MUL * sizeof(char));
                                wCapacity *= GROWTH_MUL;

                                if (num == NULL) {
                                    error_exit(ERR_INTERNAL, actualLine,
                                               "Chyba při realokaci");

                                } else {
                                    num[nSize++] = c;
                                }
                            }

                            c = read_char(input);

                            if (c == '+' || c == '-') {
                                if (nSize < wCapacity) {
                                    num[nSize++] = c;
                                } else {
                                    num = realloc(num,
                                                  wCapacity * GROWTH_MUL * sizeof(char));
                                    wCapacity *= GROWTH_MUL;

                                    if (num == NULL) {
                                        error_exit(ERR_INTERNAL, actualLine,
                                                   "Chyba při realokaci");

                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                                c = read_char(input);
                            }

                            if (isdigit(c)) {
                                if (nSize < wCapacity) {
                                    num[nSize++] = c;
                                } else {
                                    num = realloc(num,
                                                  wCapacity * GROWTH_MUL * sizeof(char));
                                    wCapacity *= GROWTH_MUL;

                                    if (num == NULL) {
                                        error_exit(ERR_INTERNAL, actualLine,
                                                   "Chyba při realokaci");

                                    } else {
                                        num[nSize++] = c;
                                    }
                                }
                            } else {
                                error_exit(ERR_LEX, actualLine,
                                           "Chyba zapsání exponentu - za 'e' "
                                           "nic není");
                            }

                            c = read_char(input);

                            while (isdigit(c) || c == '_') {
                                if (c == '_') {
                                    if (nSize > 0 && previousChar != '_') {
                                        // "_" se nezapisují
                                    } else {
                                        error_exit(ERR_LEX, actualLine,
                                                   "Chybný zápis _ v čísle");
                                    }
                                } else {
                                    if (nSize < wCapacity) {
                                        num[nSize++] = c;

                                    } else {
                                        num = realloc(
                                            num, wCapacity * GROWTH_MUL * sizeof(char));
                                        wCapacity *= GROWTH_MUL;

                                        if (num == NULL) {
                                            error_exit(ERR_INTERNAL, actualLine,
                                                       "Chyba při realokaci");

                                        } else {
                                            num[nSize++] = c;
                                        }
                                    }
                                }

                                previousChar = c;
                                c = read_char(input);
                            }
                            if (previousChar == '_') {
                                error_exit(
                                    ERR_LEX, actualLine,
                                    "Podtržítko na konci čísla");
                            }
                        }

                    } else {
                        if (c == '_') {
                            error_exit(
                                ERR_LEX, actualLine,
                                "Podtržítko jako první znak za desetinnou "
                                "tečkou");
                        }

                        if (nSize < wCapacity) {
                            num[nSize++] = '\0';
                        } else {
                            num = realloc(num, wCapacity + sizeof(char));

                            if (num == NULL) {
                                error_exit(ERR_INTERNAL, actualLine,
                                           "Chyba při realokaci");
                            }

                            wCapacity += 1;
                            num[nSize++] = '\0';
                        }

                        int number = (int)strtol(num, NULL, 10);
                        create_new_token_with_int(&tokenArray, number);
                        create_new_token(&tokenArray, TOKEN_DOT);
                        unread_char(c, input);
                        state = STATE_START;
                        free(num);
                        break;
                    }
                }

                if (c == '_') {
                    error_exit(ERR_LEX, actualLine,
                               "Podtržítko jako první znak za desetinnou "
                               "tečkou");
                }

                if (nSize < wCapacity) {
                    num[nSize++] = '\0';
                } else {
                    num = realloc(num, wCapacity + sizeof(char));

                    if (num == NULL) {
                        error_exit(ERR_INTERNAL, actualLine,
                                   "Chyba při realokaci");
                    }

                    wCapacity += 1;
                    num[nSize++] = '\0';
                }

                if (!isDouble) {
                    if (c == 'd' || c == 'D') {
                        error_exit(ERR_LEX, actualLine,
                                   "d/D na konci čísla co není typu Double");
                    }

                    int number = (int)strtol(num, NULL, 10);
                    create_new_token_with_int(&tokenArray, number);
                } else {
                    if (c == 'd' || c == 'D') c = read_char(input);
                    double number = strtod(num, NULL);
                    create_new_token_with_double(&tokenArray, number);
                }

                unread_char(c, input);

                free(num);
                state = STATE_START;
                break;
            }
            case STATE_ASSIGN: { // = nebo ==
                c = read_char(input);

                if (c == '=') {
                    create_new_token(&tokenArray, TOKEN_EQL);
                } else {
                    create_new_token(&tokenArray, TOKEN_ASSIGN);
                    unread_char(c, input);
                }

                state = STATE_START;
                break;
            }
            case STATE_STRING: { // řetězcový literál
                int wCapacity = INITIAL_BUFFER_SIZE;
                int wSize = 0;
                char* word;

                c = read_char(input);  // přeskočení počáteční "
                word = malloc(wCapacity * sizeof(char));

                if (word == NULL) {
                    error_exit(ERR_INTERNAL, actualLine, "Chyba při alokaci");
                }

                if (c == '"') {
                    if ((c = read_char(input)) == '"') {
                        int counter = 0;
                        c = read_char(input);

                        while (counter < MULTILINE_SIZE && c != EOF) {
                            if (c == '"') {
                                counter++;
                                c = read_char(input);
                                continue;
                            } else {
                                if (counter == 1) {
                                    if (wSize < wCapacity) {
                                        word[wSize++] = '"';
                                    } else {
                                        word = realloc(
                                            word, wCapacity * GROWTH_MUL * sizeof(char));
                                        wCapacity *= GROWTH_MUL;

                                        if (word == NULL) {
                                            error_exit(ERR_INTERNAL, actualLine,
                                                       "Chyba při realokaci");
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
                                            word, wCapacity * GROWTH_MUL * sizeof(char));
                                        wCapacity *= GROWTH_MUL;

                                        if (word == NULL) {
                                            error_exit(ERR_INTERNAL, actualLine,
                                                       "Chyba při realokaci");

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
                                    realloc(word, wCapacity * GROWTH_MUL * sizeof(char));
                                wCapacity *= GROWTH_MUL;

                                if (word == NULL) {
                                    error_exit(ERR_INTERNAL, actualLine,
                                               "Chyba při realokaci");

                                } else {
                                    word[wSize++] = c;
                                }
                            }

                            c = read_char(input);
                        }

                        if (c == EOF && counter != MULTILINE_SIZE) {
                            error_exit(ERR_LEX, actualLine,
                                       "Chybný zápis víceřádkového stringu");
                        } else {
                            if (wSize < wCapacity) {
                                word[wSize++] = '\0';
                            } else {
                                word =
                                    realloc(word, wCapacity * GROWTH_MUL * sizeof(char));
                                wCapacity *= GROWTH_MUL;

                                if (word == NULL) {
                                    error_exit(ERR_INTERNAL, actualLine,
                                               "Chyba při realokaci");

                                } else {
                                    word[wSize++] = '\0';
                                }
                            }

                            create_new_token_with_string(
                                &tokenArray, TOKEN_STRING_LITERAL, word);
                            unread_char(c, input);
                            state = STATE_START;
                            break;
                        }
                    } else {
                        word[0] = '\0';
                        create_new_token_with_string(
                            &tokenArray, TOKEN_STRING_LITERAL, word);
                        unread_char(c, input);
                        state = STATE_START;
                        break;
                    }
                } else {
                    while (c != '"') {
                        if (wSize < wCapacity) {
                            if (c == '\\') {
                                c = read_char(input);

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
                                        free(word);
                                        error_exit(ERR_LEX, actualLine,
                                                   "Chybný zápis stringu");
                                    }
                                }
                            } else if (c == '\n') {
                                free(word);
                                error_exit(ERR_LEX, actualLine,
                                           "Chybný zápis stringu");
                            } else if (c == EOF) {
                                free(word);
                                error_exit(ERR_LEX, actualLine,
                                           "Chybný zápis stringu");
                            } else {
                                word[wSize++] = c;
                            }

                        } else {
                            word = realloc(word, wCapacity * GROWTH_MUL * sizeof(char));
                            wCapacity *= GROWTH_MUL;

                            if (word == NULL) {
                                error_exit(ERR_INTERNAL, actualLine,
                                           "Chyba při realokaci");
                            } else {
                                unread_char(c, input);
                            }
                        }
                        c = read_char(input);
                    }

                    if (wSize < wCapacity) {
                        word[wSize++] = '\0';
                    } else {
                        word = realloc(word, wCapacity * GROWTH_MUL * sizeof(char));
                        wCapacity *= GROWTH_MUL;
                        if (word == NULL) {
                            error_exit(ERR_INTERNAL, actualLine,
                                       "Chyba při realokaci");
                        } else {
                            word[wSize++] = '\0';
                        }
                    }

                    create_new_token_with_string(&tokenArray,
                                                 TOKEN_STRING_LITERAL, word);

                    state = STATE_START;
                    break;
                }
                break;
            }
            case STATE_MAIN: { // @main
                int wCapacity = INITIAL_BUFFER_SIZE;
                int wSize = 0;
                char* word;

                c = read_char(input);

                word = malloc(wCapacity * sizeof(char));

                if (word == NULL) {
                    error_exit(ERR_INTERNAL, actualLine, "Chyba při alokaci");
                }

                while (isalpha(c) || isdigit(c) || c == '_') {
                    if (wSize < wCapacity) {
                        word[wSize++] = c;
                    } else {
                        char* temp =
                            realloc(word, wCapacity * GROWTH_MUL * sizeof(char));
                        wCapacity *= GROWTH_MUL;
                        if (temp == NULL) {
                            error_exit(ERR_INTERNAL, actualLine,
                                       "Chyba při alokaci");
                        }

                        word = temp;
                        word[wSize++] = c;
                    }
                    c = read_char(input);
                }

                if (wSize < wCapacity) {
                    word[wSize] = '\0';
                } else {
                    char* temp = realloc(word, wCapacity * GROWTH_MUL * sizeof(char));
                    wCapacity *= GROWTH_MUL;
                    if (temp == NULL) {
                        error_exit(ERR_INTERNAL, actualLine,
                                   "Chyba při alokaci");
                    }
                    word = temp;
                    word[wSize] = '\0';
                }

                if (!strcmp(word, "main")) {
                    state = STATE_START;
                    unread_char(c, input);
                    free(word);
                    create_new_token(&tokenArray, TOKEN_MAIN);

                } else {
                    free(word);
                    error_exit(ERR_LEX, actualLine, "Po @ nenásleduje main");
                }

                break;
            }
            case STATE_CONTINUATION: { // pokračovací řádek uvnitř závorek
                int counter = 0;

                while (c != EOF && c == ' ') {
                    counter++;
                    c = read_char(input);
                }

                if (c == EOF) break;
                if (c == '\n') break;

                if (top(&stack).x >= counter) {
                    error_exit(ERR_SYNTAX, actualLine,
                               "Chybné odsazení u víceřádkového výrazu");
                }

                unread_char(c, input);
                state = STATE_START;

                break;
            }
            case STATE_SLASH: { // dělení nebo komentář
                bool isOnMoreLines = false;

                c = read_char(input);

                if (c == '/') {
                    while (c != '\n' && c != EOF) c = read_char(input);
                    unread_char(c, input);

                } else if (c == '*') {
                    int counter = 1;

                    while (counter != 0) {
                        c = read_char(input);
                        if (c == EOF) break;

                        if (c == '/') {
                            c = read_char(input);
                            if (c == '*') {
                                counter++;
                            } else {
                                unread_char(c, input);
                            }
                        } else if (c == '*') {
                            c = read_char(input);
                            if (c == '/') {
                                counter--;
                            } else {
                                unread_char(c, input);
                            }
                        } else if (c == '\n') {
                            isOnMoreLines = true;
                        }
                    }

                    if (counter > 0) {
                        error_exit(ERR_LEX, actualLine, "Neukončený komentář");
                    }

                    if (isOnMoreLines) {
                        do {
                            c = read_char(input);
                        } while (c == ' ' || c == '\t');

                        if (c != '\n' && c != EOF) {
                            error_exit(
                                ERR_LEX, actualLine,
                                "Za víceřádkovým komentářem následuje kód");
                        }
                        unread_char(c, input);
                    }

                } else {
                    unread_char(c, input);
                    create_new_token(&tokenArray, TOKEN_DIV);
                }

                state = STATE_START;
                break;
            }
            case STATE_LESS: { // < nebo <=
                c = read_char(input);

                if (c == '=') {
                    create_new_token(&tokenArray, TOKEN_LSSREQL);
                } else {
                    create_new_token(&tokenArray, TOKEN_LSSR);
                    unread_char(c, input);
                }
                state = STATE_START;
                break;
            }
            case STATE_GREATER: { // > nebo >=
                c = read_char(input);

                if (c == '=') {
                    create_new_token(&tokenArray, TOKEN_GRTREQL);
                } else {
                    create_new_token(&tokenArray, TOKEN_GRTR);
                    unread_char(c, input);
                }
                state = STATE_START;
                break;
            }
            case STATE_LINE_START: { // začátek řádku, odsazení
                int count = 0;
                bool hasTab = false;

                while (c != EOF && (c == ' ' || c == '\t')) {
                    if (c == '\t') {
                        hasTab = true;
                    } else {
                        count++;
                    }
                    c = read_char(input);
                }

                tokenLine = actualLine;
                tokenColumn = actualColumn;

                if (c == '\n') {
                    state = STATE_LINE_START;
                    break;
                }

                if (c == EOF) break;

                // kontrola komentáře
                bool slash = false;
                bool isOnMoreLines = false;
                if (c == '/') {
                    c = read_char(input);

                    if (c == '/') {
                        while (c != '\n' && c != EOF) c = read_char(input);
                        state = STATE_LINE_START;
                        break;

                    } else if (c == '*') {
                        int counter = 1;

                        while (counter != 0) {
                            c = read_char(input);
                            if (c == EOF) break;

                            if (c == '/') {
                                c = read_char(input);
                                if (c == '*') {
                                    counter++;
                                } else {
                                    unread_char(c, input);
                                }
                            } else if (c == '*') {
                                c = read_char(input);
                                if (c == '/') {
                                    counter--;
                                } else {
                                    unread_char(c, input);
                                }
                            } else if (c == '\n') {
                                isOnMoreLines = true;
                            }
                        }

                        if (counter > 0) {
                            error_exit(ERR_LEX, actualLine,
                                       "Neukončený komentář");
                        }

                        do {
                            c = read_char(input);
                        } while (c == ' ' || c == '\t');

                        if (isOnMoreLines) {
                            if (c != '\n' && c != EOF) {
                                error_exit(
                                    ERR_LEX, actualLine,
                                    "Za víceřádkovým komentářem následuje kód");
                            }
                        }

                        if (c == '\n') {
                            state = STATE_LINE_START;
                            break;
                        }

                        if (c == EOF) break;

                    } else {
                        slash = true;
                    }
                }

                if (hasTab) {
                    error_exit(ERR_LEX, actualLine,
                               "Tabulátor na začátku řádku");
                }

                if (is_empty(&stack) || count > top(&stack).x) {
                    TData data;
                    data.x = count;
                    push(&stack, data);

                    create_new_token(&tokenArray, TOKEN_INDENT);

                } else if (!is_empty(&stack) && count < top(&stack).x) {
                    while (top(&stack).x > count) {
                        pop(&stack);
                        create_new_token(&tokenArray, TOKEN_DEDENT);
                    }

                    if (top(&stack).x != count) {
                        error_exit(ERR_LEX, actualLine, "Chybné odsazení");
                    }
                }

                isStartOfNewLine = false;

                if (slash) create_new_token(&tokenArray, TOKEN_DIV);

                unread_char(c, input);

                state = STATE_START;
                break;
            }
            case STATE_NOT: { // ! nebo !=
                c = read_char(input);
                if (c == '=') {
                    create_new_token(&tokenArray, TOKEN_NEQL);
                } else {
                    create_new_token(&tokenArray, TOKEN_NOT);
                    unread_char(c, input);
                }
                state = STATE_START;
                break;
            }
            case STATE_AND: { // &&
                c = read_char(input);
                if (c == '&') {
                    create_new_token(&tokenArray, TOKEN_AND);
                } else {
                    error_exit(ERR_LEX, actualLine, "Neznámý znak");
                }
                state = STATE_START;
                break;
            }
            case STATE_OR: { // ||
                c = read_char(input);
                if (c == '|') {
                    create_new_token(&tokenArray, TOKEN_OR);
                } else {
                    error_exit(ERR_LEX, actualLine, "Neznámý znak");
                }
                state = STATE_START;
                break;
            }
        }
    }

    if (!isStartOfNewLine) {
        create_new_token(&tokenArray, TOKEN_NEWLINE);
    }

    while (top(&stack).x > 0) {
        pop(&stack);
        create_new_token(&tokenArray, TOKEN_DEDENT);
    }

    create_new_token(&tokenArray, TOKEN_EOF);

    pop(&stack);

    return tokenArray;

}  // konec funkce getToken

void create_new_token(TokenArray* tokenArray, enum TType type) {
    Token token;
    token.type = type;
    token.tokenData.string = NULL;
    token.line = tokenLine;
    token.column = tokenColumn;
    add_token(tokenArray, token);
}

void create_new_token_with_string(TokenArray* tokenArray, enum TType type,
                                  char string[]) {
    Token token;
    token.type = type;
    token.tokenData.string = string;
    token.line = tokenLine;
    token.column = tokenColumn;
    add_token(tokenArray, token);
}

void create_new_token_with_int(TokenArray* tokenArray, int number) {
    Token token;
    token.type = TOKEN_INT_LITERAL;
    token.tokenData.intLit = number;
    token.line = tokenLine;
    token.column = tokenColumn;
    add_token(tokenArray, token);
}

void create_new_token_with_double(TokenArray* tokenArray, double number) {
    Token token;
    token.type = TOKEN_DOUBLE_LITERAL;
    token.tokenData.doubleLit = number;
    token.line = tokenLine;
    token.column = tokenColumn;

    add_token(tokenArray, token);
}

int read_char(FILE* input) {
    int c = getc(input);

    if (c == EOF) {
        return c;
    }

    if (c == '\n') {
        prevLastColumn = actualColumn;
        actualColumn = 0;
        actualLine++;
    } else {
        actualColumn++;
    }

    return c;
}

void unread_char(int c, FILE* input) {
    if (c == EOF) {
        return;
    }

    if (c == '\n') {
        actualLine--;
        actualColumn = prevLastColumn;
    } else {
        actualColumn--;
    }

    ungetc(c, input);
}
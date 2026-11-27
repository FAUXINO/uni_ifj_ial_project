/**
 * @file token_array.h
 * @brief Hlavičkový soubor pro pole tokenů
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#ifndef TOKEN_ARRAY_H
#define TOKEN_ARRAY_H
#include <stddef.h>

#include "token.h"

/**
 * @brief Dynamické pole tokenů.
 */
typedef struct tokenArray {
    Token *token;    /**< Pole tokenů. */
    size_t size;     /**< Aktuální počet uložených tokenů. */
    size_t capacity; /**< Aktuální kapacita pole. */

} TokenArray;

/**
 * @brief Inicializuje prázdné pole tokenů s počáteční kapacitou.
 * @param tokenArray Pole tokenů.
 */
void init_token_array(TokenArray *tokenArray);

/**
 * @brief Přidá token na konec pole, při zaplnění zdvojnásobí kapacitu.
 * @param tokenArray Pole tokenů.
 * @param token Přidávaný token.
 */
void add_token(TokenArray *tokenArray, Token token);

/**
 * @brief Vrátí token na zadaném indexu.
 * @param tokenArray Pole tokenů.
 * @param n Index tokenu.
 * @return Token na indexu n.
 */
Token get_token(TokenArray *tokenArray, size_t n);

/**
 * @brief Uvolní pole tokenů.
 * @param tokenArray Pole tokenů.
 */
void free_token_array(TokenArray *tokenArray);

/**
 * @brief Vypíše všechny tokeny na standardní výstup (pro ladění).
 * @param tokenArray Pole tokenů.
 */
void print_token_array(TokenArray *tokenArray);

/**
 * @brief Převod tokenů na bezprefixovou verzi. (bez TOKEN_)
 * @param type Typ tokenu.
 * @return Název typu tokenu.
 */
const char *token_type_to_string(enum TType type);

#endif

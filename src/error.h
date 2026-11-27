/**
 * @file error.h
 * @brief Hlavičkový soubor pro chyby v programu
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Filip Hájek (xhajekf00)
 */

#ifndef ERROR_H
#define ERROR_H

/**
 * @brief Typy chyb v programu
 */
typedef enum {
    ERR_LEX = 1,                /**< Lexikální chyba */
    ERR_SYNTAX = 2,             /**< Syntaktická chyba */
    ERR_SEMANTIC_UNDEFINED = 3, /**< Semantická chyba - nedefinovaná proměnná,
                                                               funkce nebo typ, chybějící @main */
    ERR_REDEFINITION = 4,       /**< Semantická chyba - redefinice proměnné nebo funkce */
    ERR_CALL = 5,               /**< Semantická chyba - volání funkce s nesprávnými argumenty,
                                                   nepovolené parametry u @main */
    ERR_TYPE = 6,               /**< Semantická chyba - nesedí typy ve výrazu, přiřazení,
                                                   inicializaci, návratové hodnotě nebo podmínce, případně
                                                   nejde typ odvodit */
    ERR_READONLY = 7,           /**< Semantická chyba - přiřazení do proměnné definované
                                                       přes val nebo do parametru funkce */
    ERR_SEMANTIC_OTHER = 10,    /**< Semantická chyba - jiná než výše uvedené */
    ERR_INTERNAL = 99           /**< Interní chyba překladače */
} ErrorCode;

/**
 * @brief Funkce pro ukončení programu s chybou
 * @note Funkce vypíše chybovou zprávu na stderr a ukončí program s příslušným
 * návratovým kódem.
 * @note Volající funkce po ní nepokračuje, protože funkce volá exit().
 * @param code Kód chyby
 * @param line Číslo řádku chyby, pokud je 0 nebo méně, do zprávy se nevypíše
 * @param message Zpráva o chybě
 */
void error_exit(ErrorCode code, int line, const char *message);

#endif
/**
 * @file parser.h
 * @brief Hlavní hlavičkový soubor pro syntaktickou analýzu.
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Petr Novák (xnovakp02)
 */

#ifndef PARSER_H
#define PARSER_H
#include <stdbool.h>

#include "ast.h"
#include "token_array.h"

/** @brief Stav parseru / syntaktického analyzátoru */
typedef struct {
    TokenArray *tokens;  /**< Pole tokenů */
    size_t currentIndex; /**< Aktuální index v poli tokenů */
} Parser;

/**
 * @brief Hlavní funkce pro syntaktickou analýzu
 * @param tokens Pole tokenů
 * @return Ukazatel na kořen AST (Abstract Syntax Tree)
 */
ASTNode *parse(TokenArray *tokens);

/**
 * @brief Funkce sloužící k získání tokenu na aktuální pozici / offsetu parseru
 * @param parser Ukazatel na strukturu parseru
 * @param offset Offset od aktuální pozice parseru
 * @return Ukazatel na token na dané pozici
 */
Token *peek_at(Parser *parser, size_t offset);

/**
 * @brief Funkce pro posun parseru na další token
 * @param parser Ukazatel na strukturu parseru
 */
void advance(Parser *parser);

/**
 * @brief Funkce pro vypsání chybového hlášení s chybou 2 a ukončení programu
 * při syntaktické chybě. Funkce se nevrací.
 * @param parser Ukazatel na strukturu parseru
 * @param message Chybové hlášení
 */
void syntax_error(Parser *parser, char *message);

/**
 * @brief Funkce pro očekávání konkrétního typu tokenu a posun parseru, ale jen
 * pokud je token spravného typu
 * @param parser Ukazatel na strukturu parseru
 * @param expectedType Očekávaný typ tokenu
 * @return Ukazatel na token, pokud je typu expectedType, při neočekávaném
 * tokenu volá syntax_error a program končí s chybou 2
 */
Token *expect(Parser *parser, enum TType expectedType);

/**
 * @brief Funkce pro analýzu výrazů pomocí precedenční analýzy
 * @param parser Ukazatel na strukturu parseru
 * @return Ukazatel na AST uzel reprezentující výraz
 */
ASTNode *preceden_analyze(Parser *parser);

/**
 * @brief Funkce pro porovnání čísel řádku předchozího tokenu a aktuálního
 * tokenu, aby se zjistilo zda mezi nimi byl konec fyzického řádku.
 * @param parser Ukazatel na strukturu parseru
 * @return Vrací true, pokud je před aktuálním tokenem nový řádek, jinak false
 */
bool newline_before_current(Parser *parser);

#endif // PARSER_H
/**
 * @file types.h
 * @brief Hlavičkový soubor pro typy dat používané v AST a tabulce symbolů
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Petr Novák (xnovakp02)
 * @author Filip Hájek (xhajekf00)
 */

#ifndef TYPES_H
#define TYPES_H

/**
 * @brief Typy dat používané v AST a tabulce symbolů
 */
typedef enum {
    DATA_UNKNOWN, /**< Typ dat není známý, například při deklaraci funkce bez
                                     zapsaného návratového typu */
    DATA_INT,     /**< Typ dat je celé číslo */
    DATA_DOUBLE,  /**< Typ dat je desetinné číslo */
    DATA_STRING,  /**< Typ dat je řetězec */
    DATA_BOOL,    /**< Typ dat je boolean */
    DATA_UNIT,    /**< Typ dat je unit, tedy bez návratové hodnoty */
    DATA_ANY      /**< Typ dat je libovolný, používá se jen u parametrů vestavěných
                                 funkcí */
} DataType;

#endif
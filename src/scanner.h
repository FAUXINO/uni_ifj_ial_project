/**
 * @file scanner.h
 * @brief Hlavičkový soubor lexeru
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#ifndef SCANNER_H
#define SCANNER_H
#include <stdio.h>

#include "token_array.h"

/**
 * @brief Provede lexikální analýzu celého vstupu.
 * @param input Vstupní soubor se zdrojovým programem.
 * @return Pole všech tokenů ze vstupu.
 */
TokenArray scan_tokens(FILE *input);

#endif

/**
 * @file semantic.h
 * @brief Rozhraní sémantické analýzy
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Filip Hájek (xhajekf00)
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtable.h"
/**
 * @brief Funkce prochází AST ve 2 průchodech: nejprve hlavičky funkcí a poté
 * těla funkcí, při tom se do uzlů AST zapisují odvozené typy.
 * @note První nalezená chyba ukončí program přes error_exit() a funkce se
 * nevrací.
 * @note Při úspěchu se funkce normálně vrátí.
 * @param program Kořen AST, který reprezentuje celý program, musí být platný
 * ukazatel
 * @param st Tabulka symbolů po st_init, analýza do ní přidá funkce programu
 */
void semantic_analyze(ASTNode* program, SymTable* st);

#endif
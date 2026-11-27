/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Jan Blaška (xblaskj00)
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include <stdio.h>

#include "ast.h"

/**
 * Spuštění generování celého programu IFJcode26.
 * @param node Ukazatel na kořenový uzel stromu.
 */
void code_gen(ASTNode *node);

/**
 * Vypíše úvodní hlavičku cílového kódu .IFJcode26 na standardní výstup.
 */
void emit_header(void);

/**
 * Vypíše řetězcový literál na stdout ve formátu string@... se správnými
 * dekadickými escape sekvencemi \xyz dle specifikace IFJcode26.
 * @param str Vstupní C řetězec ukončený nulovým znakem.
 */
void emit_string_literal(const char *str);

/**
 * Vypíše literál pravdu, nebo nepravdu v ve formátu bool@... na stdout.
 * @param value pravda, nebo nepravda.
 */
void emit_bool_literal(bool value);

/**
 * Vypíše celočíselný literál ve formátu int@... na stdout.
 * @param value Celočíselná hodnota.
 */
void emit_int_literal(long long int value);

/**
 * Vypíše desetinný literál ve formátu float@... na stdout.
 * @param value Desetinná hodnota typu double.
 */
void emit_double_literal(double value);

/**
 * Vrátí nové unikátní ID pro návěští.
 * @return Celočíselný identifikátor návěští.
 */
int get_unique_label_id(void);

/**
 * Vypíše nil na stdout.
 */
void emit_nil_literal(void);

#endif // CODEGEN_H
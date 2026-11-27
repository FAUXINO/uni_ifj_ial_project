/**
 * @file zasobnik.h
 * @brief Hlavičkový soubor zásobníku
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#ifndef ZASOBNIK_H
#define ZASOBNIK_H
#include <stdbool.h>

/**
 * @brief Data uložená v prvku zásobníku.
 *
 * Unie umožňuje uložit číslo i ukazatel.
 **/
typedef union tdata {
    int x;
    void *ptr;
} TData;

/**
 * @brief Prvek zásobníku - uzel jednosměrného vázaného seznamu.
 * */
typedef struct tselem {
    TData data;
    struct tselem *next;

} TSElem;

/**
 * @brief Zásobník implementovaný jednosměrně vázaným seznamem.
 * */
typedef struct tstack {
    TSElem *top;
} TStack;

/**
 * @brief Inicializuje prázdný zásobník.
 * @param s Zásobník.
 */
void init_stack(TStack *s);

/**
 * @brief Vloží data na vrchol zásobníku.
 * @param s Zásobník.
 * @param d Vkládaná data.
 */
void push(TStack *s, TData d);

/**
 * @brief Odstraní prvek z vrcholu zásobníku.
 * @param s Zásobník.
 */
void pop(TStack *s);

/**
 * @brief Vrátí data z vrcholu zásobníku bez jejich odebrání.
 * @param s Zásobník, nesmí být prázdný.
 * @return Data na vrcholu zásobníku.
 */
TData top(TStack *s);

/**
 * @brief Zjistí, zda je zásobník prázdný.
 * @param s Zásobník.
 * @return true pokud je prázdný, jinak false.
 */
bool is_empty(TStack *s);
#endif
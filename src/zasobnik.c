/**
 * @file zasobnik.c
 * @brief Implementační soubor zásobníku
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#include "zasobnik.h"

#include "error.h"
#include <stdio.h>
#include <stdlib.h>

void init_stack(TStack *s) { s->top = NULL; }

void push(TStack *s, TData d) {
    TSElem *newElemPtr = malloc(sizeof(TSElem));
    if (newElemPtr == NULL) {
        error_exit(ERR_INTERNAL, 0, "Chyba při alokaci");
    }
    newElemPtr->data = d;
    newElemPtr->next = s->top;
    s->top = newElemPtr;
}

void pop(TStack *s) {
    TSElem *elemPtr;
    if (s->top != NULL) {
        elemPtr = s->top;
        s->top = elemPtr->next;
        free(elemPtr);
    }
}

TData top(TStack *s) {
    if (s->top == NULL) {
        error_exit(ERR_INTERNAL, 0, "Zásobník je prázdný");
    }
    return s->top->data;
}

bool is_empty(TStack *s) { return (s->top == NULL); }

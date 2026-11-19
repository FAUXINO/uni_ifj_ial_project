/**
 * @file zasobnik.c
 * @brief Implementační soubor zásobníku
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#include "zasobnik.h"

#include <stdio.h>
#include <stdlib.h>

void InitStack(TStack* s) { s->top = NULL; }

void Push(TStack* s, TData d) {
    TSElem* newElemPtr = malloc(sizeof(TSElem));
    if (newElemPtr == NULL) {
        fprintf(stderr, "Chyba při alokaci - Push - Zásobník");
        exit(1);
    }
    newElemPtr->data = d;
    newElemPtr->next = s->top;
    s->top = newElemPtr;
}

void Pop(TStack* s) {
    TSElem* elemPtr;
    if (s->top != NULL) {
        elemPtr = s->top;
        s->top = elemPtr->next;
        free(elemPtr);
    }
}

TData Top(TStack* s) {
    if (s->top == NULL) {
        fprintf(stderr, "Zásobník je prádný! \n");
        exit(1);
    }
    return s->top->data;
}

bool IsEmpty(TStack* s) { return (s->top == NULL); }

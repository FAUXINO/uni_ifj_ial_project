/**
 * @file zasobnik.c
 * @brief Implementační soubor zásobníku
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#include "zasobnik.h"

#include <stdio.h>
#include <stdlib.h>

void init_stack(TStack* s) { s->top = NULL; }

void push(TStack* s, TData d) {
	TSElem* newElemPtr = malloc(sizeof(TSElem));
	if (newElemPtr == NULL) {
		fprintf(stderr, "Chyba při alokaci - push - Zásobník");
		exit(1);
	}
	newElemPtr->data = d;
	newElemPtr->next = s->top;
	s->top = newElemPtr;
}

void pop(TStack* s) {
	TSElem* elemPtr;
	if (s->top != NULL) {
		elemPtr = s->top;
		s->top = elemPtr->next;
		free(elemPtr);
	}
}

TData top(TStack* s) {
	if (s->top == NULL) {
		fprintf(stderr, "Zásobník je prádný! \n");
		exit(1);
	}
	return s->top->data;
}

bool is_empty(TStack* s) { return (s->top == NULL); }

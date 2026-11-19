/**
 * @file zasobnik.h
 * @brief Hlavničkový soubor zásobníku
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#ifndef ZASOBNIK_H
#define ZASOBNIK_H
#include <stdbool.h>

typedef union tdata {
	int x;
	void* ptr;
} TData;

typedef struct tselem {
	TData data;
	struct tselem* next;

} TSElem;

typedef struct tstack {
	TSElem* top;
} TStack;

void init_stack(TStack* s);
void push(TStack* s, TData d);
void pop(TStack* s);
TData top(TStack* s);
bool is_empty(TStack* s);
#endif
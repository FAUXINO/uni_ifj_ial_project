#ifndef ZASOBNIK_H
#define ZASOBNIK_H
#include <stdbool.h>

typedef union tdata
{
	int x;
	void* ptr;
} TData;

typedef struct tselem
{
	TData data;
	struct tselem* next;

} TSElem;

typedef struct tstack
{
	TSElem* top;
} TStack;

void InitStack(TStack* s);
void Push(TStack* s, TData d);
void Pop(TStack* s);
TData Top(TStack* s);
bool IsEmpty(TStack* s);
#endif
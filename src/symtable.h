#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

#include "hashtable.h"
#include "types.h"
#include "zasobnik.h"

typedef struct {
	DataType type;
	bool isMutable;
} SymVar;

typedef struct {
	size_t paramCount;
	DataType returnType;
	DataType* paramTypes;
	bool hasReturnType;
	bool isBuiltin;
} SymFunc;

typedef struct {
	HashTable* functions;
	TStack scopes;
} SymTable;

bool st_init(SymTable* st);
void st_destroy(SymTable* st);
bool st_enter_scope(SymTable* st);
void st_leave_scope(SymTable* st);
bool st_add_var(SymTable* st, const char* name, DataType type, bool isMutable);
SymVar* st_find_var(SymTable* st, const char* name);
bool st_add_func(SymTable* st, const char* name, SymFunc* func);
SymFunc* st_find_func(SymTable* st, const char* name);

#endif

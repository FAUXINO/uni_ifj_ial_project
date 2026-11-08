#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

#include "hashtable.h"
#include "zasobnik.h"

typedef enum
{
	TYPE_UNKNOWN,
	TYPE_INT,
	TYPE_DOUBLE,
	TYPE_STRING,
	TYPE_UNIT,
	TYPE_BOOLEAN,
	TYPE_ANY
} DataType;

typedef struct
{
	DataType type;
	bool is_mutable;
} SymVar;

typedef struct
{
	size_t param_count;
	DataType return_type;
	DataType* param_types;
	bool has_return_type;
	bool is_builtin;
} SymFunc;

typedef struct
{
	HashTable* functions;
	TStack scopes;
} SymTable;

bool st_init(SymTable* st);
void st_destroy(SymTable* st);
bool st_enter_scope(SymTable* st);
void st_leave_scope(SymTable* st);
bool st_add_var(SymTable* st, const char* name, DataType type, bool is_mutable);
SymVar* st_find_var(SymTable* st, const char* name);
bool st_add_func(SymTable* st, const char* name, SymFunc* func);
SymFunc* st_find_func(SymTable* st, const char* name);

#endif

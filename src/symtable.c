#include "symtable.h"

#include <stdlib.h>

bool st_init(SymTable* st)
{
	st->functions = ht_create(7);
	if (st->functions == NULL)
	{
		return false;
	}
	InitStack(&st->scopes);
	return true;
}

bool st_enter_scope(SymTable* st)
{
	HashTable* table = ht_create(7);
	if (table == NULL)
	{
		return false;
	}
	TData data;
	data.ptr = table;
	Push(&st->scopes, data);
	return true;
}

void st_leave_scope(SymTable* st)
{
	if (!IsEmpty(&st->scopes))
	{
		HashTable* table = Top(&st->scopes).ptr;
		for (size_t i = 0; i < table->capacity; i++)
		{
			if (table->slots[i].status == HT_SLOT_OCCUPIED)
			{
				free(table->slots[i].data);
			}
		}
		ht_destroy(table);
		Pop(&st->scopes);
	}
}

bool st_add_var(SymTable* st, const char* name, DataType type, bool is_mutable)
{
	if (IsEmpty(&st->scopes))
	{
		return false;
	}
	HashTable* table = Top(&st->scopes).ptr;
	if (ht_contains(table, name))
	{
		return false;
	}
	SymVar* var = malloc(sizeof(SymVar));
	if (var == NULL)
	{
		return false;
	}
	var->type = type;
	var->is_mutable = is_mutable;
	if (!ht_insert(table, name, var))
	{
		free(var);
		return false;
	}
	return true;
}

SymVar* st_find_var(SymTable* st, const char* name)
{
	TSElem* current = st->scopes.top;
	while (current != NULL)
	{
		HashTable* table = current->data.ptr;
		SymVar* var = ht_get(table, name);
		if (var != NULL)
		{
			return var;
		}
		current = current->next;
	}
	return NULL;
}

bool st_add_func(SymTable* st, const char* name, SymFunc* func)
{
	if (ht_contains(st->functions, name))
	{
		return false;
	}
	return ht_insert(st->functions, name, func);
}

SymFunc* st_find_func(SymTable* st, const char* name)
{
	return ht_get(st->functions, name);
}

void st_destroy(SymTable* st)
{
	for (size_t i = 0; i < st->functions->capacity; i++)
	{
		if (st->functions->slots[i].status == HT_SLOT_OCCUPIED)
		{
			SymFunc* func = st->functions->slots[i].data;
			free(func->param_types);
			free(func);
		}
	}
	ht_destroy(st->functions);
	while (!IsEmpty(&st->scopes))
	{
		st_leave_scope(st);
	}
	st->functions = NULL;
	st->scopes.top = NULL;
}
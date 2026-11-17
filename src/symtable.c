#include "symtable.h"

#include <stdlib.h>

static bool st_add_builtin(SymTable* st, const char* name, DataType return_type,
						   size_t param_count, const DataType* params);
static bool st_add_builtins(SymTable* st);

bool st_init(SymTable* st) {
	st->functions = ht_create(7);
	if (st->functions == NULL) {
		return false;
	}
	InitStack(&st->scopes);
	if (!st_add_builtins(st)) {
		st_destroy(st);
		return false;
	}
	return true;
}

bool st_enter_scope(SymTable* st) {
	HashTable* table = ht_create(7);
	if (table == NULL) {
		return false;
	}
	TData data;
	data.ptr = table;
	Push(&st->scopes, data);
	return true;
}

void st_leave_scope(SymTable* st) {
	if (!IsEmpty(&st->scopes)) {
		HashTable* table = Top(&st->scopes).ptr;
		ht_foreach(table, free);
		ht_destroy(table);
		Pop(&st->scopes);
	}
}

bool st_add_var(SymTable* st, const char* name, DataType type,
				bool is_mutable) {
	if (IsEmpty(&st->scopes)) {
		return false;
	}
	HashTable* table = Top(&st->scopes).ptr;
	if (ht_contains(table, name)) {
		return false;
	}
	SymVar* var = malloc(sizeof(SymVar));
	if (var == NULL) {
		return false;
	}
	var->type = type;
	var->is_mutable = is_mutable;
	if (!ht_insert(table, name, var)) {
		free(var);
		return false;
	}
	return true;
}

SymVar* st_find_var(SymTable* st, const char* name) {
	TSElem* current = st->scopes.top;
	while (current != NULL) {
		HashTable* table = current->data.ptr;
		SymVar* var = ht_get(table, name);
		if (var != NULL) {
			return var;
		}
		current = current->next;
	}
	return NULL;
}

bool st_add_func(SymTable* st, const char* name, SymFunc* func) {
	if (ht_contains(st->functions, name)) {
		return false;
	}
	return ht_insert(st->functions, name, func);
}

SymFunc* st_find_func(SymTable* st, const char* name) {
	return ht_get(st->functions, name);
}
static void free_symfunc(void* data) {
	SymFunc* func = (SymFunc*)data;
	free(func->param_types);
	free(func);
}
void st_destroy(SymTable* st) {
	if (st->functions == NULL) {
		return;
	}
	ht_foreach(st->functions, free_symfunc);
	ht_destroy(st->functions);
	while (!IsEmpty(&st->scopes)) {
		st_leave_scope(st);
	}
	st->functions = NULL;
	st->scopes.top = NULL;
}
static bool st_add_builtin(SymTable* st, const char* name, DataType return_type,
						   size_t param_count, const DataType* params) {
	SymFunc* func = malloc(sizeof(SymFunc));
	if (func == NULL) {
		return false;
	}
	if (param_count > 0) {
		func->param_types = malloc(param_count * sizeof(DataType));
		if (func->param_types == NULL) {
			free(func);
			return false;
		} else {
			for (size_t i = 0; i < param_count; i++) {
				func->param_types[i] = params[i];
			}
		}
	}
	if (param_count == 0) {
		func->param_types = NULL;
	}
	func->param_count = param_count;
	func->return_type = return_type;
	func->has_return_type = true;
	func->is_builtin = true;
	if (!st_add_func(st, name, func)) {
		free(func->param_types);
		free(func);
		return false;
	}
	return true;
}

static bool st_add_builtins(SymTable* st) {
	DataType print_params[] = {DATA_ANY};
	if (!st_add_builtin(st, "print", DATA_UNIT, 1, print_params)) {
		return false;
	}
	DataType strLength_params[] = {DATA_STRING};
	if (!st_add_builtin(st, "strLength", DATA_INT, 1, strLength_params)) {
		return false;
	}
	DataType subStr_params[] = {DATA_STRING, DATA_INT, DATA_INT};
	if (!st_add_builtin(st, "subStr", DATA_STRING, 3, subStr_params)) {
		return false;
	}
	DataType ord_params[] = {DATA_STRING, DATA_INT};
	if (!st_add_builtin(st, "ord", DATA_INT, 2, ord_params)) {
		return false;
	}
	DataType chr_params[] = {DATA_INT};
	if (!st_add_builtin(st, "chr", DATA_STRING, 1, chr_params)) {
		return false;
	}
	DataType toInt_params[] = {DATA_DOUBLE};
	if (!st_add_builtin(st, "toInt", DATA_INT, 1, toInt_params)) {
		return false;
	}
	DataType floor_params[] = {DATA_DOUBLE};
	if (!st_add_builtin(st, "$floor", DATA_DOUBLE, 1, floor_params)) {
		return false;
	}
	DataType toStr_params[] = {DATA_ANY};
	if (!st_add_builtin(st, "toStr", DATA_STRING, 1, toStr_params)) {
		return false;
	}
	if (!st_add_builtin(st, "readDouble", DATA_DOUBLE, 0, NULL)) {
		return false;
	}
	if (!st_add_builtin(st, "readLine", DATA_STRING, 0, NULL)) {
		return false;
	}
	if (!st_add_builtin(st, "readInt", DATA_INT, 0, NULL)) {
		return false;
	}
	if (!st_add_builtin(st, "readBoolean", DATA_BOOL, 0, NULL)) {
		return false;
	}
	return true;
}

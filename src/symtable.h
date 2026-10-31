#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

#include "hashtable.h"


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

#endif

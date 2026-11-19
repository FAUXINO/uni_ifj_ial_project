/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Petr Novák (xnovakp02)
 */

#ifndef TYPES_H
#define TYPES_H

typedef enum {
	DATA_UNKNOWN,
	DATA_INT,
	DATA_DOUBLE,
	DATA_STRING,
	DATA_BOOL,
	DATA_UNIT,
	DATA_ANY
} DataType;

#endif
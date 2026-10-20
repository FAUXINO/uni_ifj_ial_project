/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Jan Blaška (xblaskj00)
 */

#include "codegen.h"

#include <stdio.h>
#include <stdlib.h>

void emit_header(void) { fprintf(stdout, ".IFJcode26\n"); }

void emit_string_literal(const char* str) {
	if (str == NULL) {
		return;
	}
	fprintf(stdout, "string@");

	for (int i = 0; str[i] != '\0'; i++) {
		unsigned char c = (unsigned char)str[i];

		if (c <= 32 || c == 35 || c == 92 || c >= 127) {
			fprintf(stdout, "\\%03d", c);
		} else {
			fprintf(stdout, "%c", str[i]);
		}
	}
}

void emit_bool_literal(bool value) {
	fprintf(stdout, "bool@%s", value ? "true" : "false");
}

void emit_int_literal(long long int value) {
	fprintf(stdout, "int@%lld", value);
}

void emit_double_literal(double value) { fprintf(stdout, "float@%a", value); }

static int label_id = 0;
int get_unique_label_id(void) { return ++label_id; }

void emit_nil_literal(void) { fprintf(stdout, "nil@nil"); }

/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Jan Blaška (xblaskj00)
 */

#include "codegen.h"

#include <stdio.h>
#include <stdlib.h>

void gen_function(ASTNode* node) {
	if (node == NULL || node->kind != NODE_FUNCTION) {
		return;
	}
	fprintf(stdout, "LABEL $%s\n", node->function.name);

	fprintf(stdout, "CREATEFRAME\n");
	fprintf(stdout, "PUSHFRAME\n");

	for (size_t i = node->function.paramCount; i > 0; i--) {
		fprintf(stdout, "DEFVAR LF@%s\n", node->function.params[i - 1].name);
		fprintf(stdout, "POPS LF@%s\n", node->function.params[i - 1].name);
	}
	// TODO: generování těla func_node->function.body
	fprintf(stdout, "PUSHS ");
	emit_nil_literal();
	fprintf(stdout, "\nPOPFRAME\n");
	fprintf(stdout, "RETURN\n");
}

void code_gen(ASTNode* node) {
	if (node == NULL || node->kind != NODE_PROGRAM) {
		return;
	}
	emit_header();

	fprintf(stdout, "DEFVAR GF@$tmp1\n");
	fprintf(stdout, "DEFVAR GF@$tmp2\n");
	fprintf(stdout, "DEFVAR GF@$trash\n");

	for (size_t i = 0; i < node->program.functions.size; i++) {
		ASTNode* function = node->program.functions.items[i];
		if (function->function.isMain == true) {
			fprintf(stdout, "CALL $%s\n", function->function.name);
			break;
		}
	}
	fprintf(stdout, "CLEARS\n");
	fprintf(stdout, "EXIT int@0\n");

	for (size_t i = 0; i < node->program.functions.size; i++) {
		gen_function(node->program.functions.items[i]);
	}
}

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

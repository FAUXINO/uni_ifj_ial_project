/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Jan Blaška (xblaskj00)
 */

#include "codegen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void gen_expression(ASTNode* expr);
static void gen_statement(ASTNode* stmt);
static void gen_block(ASTNode* block, bool keep_result);
static void gen_function(ASTNode* node);

ASTNode* current_function;

static bool gen_builtin_call(ASTNode* call) {
	if (call == NULL || call->functionCall.name == NULL) {
		return false;
	}
	if (strcmp(call->functionCall.name, "print") == 0) {
		gen_expression(call->functionCall.args.items[0]);
		fprintf(stdout, "POPS GF@$tmp1\n");
		fprintf(stdout, "WRITE GF@$tmp1\n");
		fprintf(stdout, "PUSHS nil@nil\n");
		return true;
	} else if (strcmp(call->functionCall.name, "readInt") == 0) {
		fprintf(stdout, "READ GF@$tmp1 int\n");
		fprintf(stdout, "PUSHS GF@$tmp1\n");
		return true;
	} else if (strcmp(call->functionCall.name, "readDouble") == 0) {
		fprintf(stdout, "READ GF@$tmp1 float\n");
		fprintf(stdout, "PUSHS GF@$tmp1\n");
		return true;
	} else if (strcmp(call->functionCall.name, "readLine") == 0) {
		fprintf(stdout, "READ GF@$tmp1 string\n");
		fprintf(stdout, "PUSHS GF@$tmp1\n");
		return true;
	}
	return false;
}

static void gen_block(ASTNode* block, bool keep_result) {}

static void gen_statement(ASTNode* stmt) {}

static void gen_expression(ASTNode* expr) {
	if (expr == NULL) {
		return;
	}
	switch (expr->kind) {
		case NODE_LITERAL:
			fprintf(stdout, "PUSHS ");
			switch (expr->dataType) {
				case DATA_INT:
					emit_int_literal(expr->literal.value.intValue);
					break;
				case DATA_BOOL:
					emit_bool_literal(expr->literal.value.boolValue);
					break;
				case DATA_DOUBLE:
					emit_double_literal(expr->literal.value.doubleValue);
					break;
				case DATA_STRING:
					emit_string_literal(expr->literal.value.stringValue);
					break;
				default:
					emit_nil_literal();
			}
			fprintf(stdout, "\n");
			break;
		case NODE_IDENTIFIER:
			fprintf(stdout, "PUSHS LF@%s\n", expr->identifier.name);
			break;
		case NODE_BINARY_OP:
			gen_expression(expr->binaryOp.left);
			gen_expression(expr->binaryOp.right);
			switch (expr->binaryOp.op) {
				case OP_ADD:
					if (expr->dataType == DATA_STRING) {
						fprintf(stdout, "POPS GF@$tmp2\n");
						fprintf(stdout, "POPS GF@$tmp1\n");
						fprintf(stdout, "CONCAT GF@$tmp1 GF@$tmp1 GF@$tmp2\n");
						fprintf(stdout, "PUSHS GF@$tmp1\n");
					} else {
						fprintf(stdout, "ADDS\n");
					}
					break;
				case OP_SUB:
					fprintf(stdout, "SUBS\n");
					break;
				case OP_MUL:
					fprintf(stdout, "MULS\n");
					break;
				case OP_DIV:
					if (expr->binaryOp.right->dataType == DATA_INT &&
						expr->binaryOp.left->dataType == DATA_INT) {
						fprintf(stdout, "IDIVS\n");
					} else {
						fprintf(stdout, "DIVS\n");
					}
					break;
				case OP_LSSR:
					fprintf(stdout, "LTS\n");
					break;
				case OP_GRTR:
					fprintf(stdout, "GTS\n");
					break;
				case OP_EQL:
					fprintf(stdout, "EQS\n");
					break;
				case OP_AND:
					fprintf(stdout, "ANDS\n");
					break;
				case OP_OR:
					fprintf(stdout, "ORS\n");
					break;
				case OP_NEQL:
					fprintf(stdout, "EQS\nNOTS\n");
					break;
				case OP_LSSREQL:
					fprintf(stdout, "GTS\nNOTS\n");
					break;
				case OP_GRTREQL:
					fprintf(stdout, "LTS\nNOTS\n");
					break;
				default:
					break;
			}
			break;
		case NODE_UNARY_OP:
			switch (expr->unaryOp.op) {
				case OP_UNARY_PLUS:
					gen_expression(expr->unaryOp.operand);
					break;

				case OP_NOT:
					gen_expression(expr->unaryOp.operand);
					fprintf(stdout, "NOTS\n");
					break;
				case OP_UNARY_MINUS:
					fprintf(stdout, "PUSHS ");
					if (expr->dataType == DATA_INT) {
						emit_int_literal(0);
					} else if (expr->dataType == DATA_DOUBLE) {
						emit_double_literal(0.0);
					}
					fprintf(stdout, "\n");

					gen_expression(expr->unaryOp.operand);
					fprintf(stdout, "SUBS\n");
					break;
				default:
					break;
			}
			break;
		case NODE_FUNCTION_CALL:
			if (gen_builtin_call(expr)) {
				break;
			}
			for (size_t i = 0; i < expr->functionCall.args.size; i++) {
				gen_expression(expr->functionCall.args.items[i]);
			}
			fprintf(stdout, "CALL $%s\n", expr->functionCall.name);
			break;
		default:
			break;
	}
}

static void gen_function(ASTNode* node) {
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

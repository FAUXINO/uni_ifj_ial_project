/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Petr Novák (xnovakp02)
 */

#ifndef AST_H
#define AST_H
#include <stdbool.h>
#include <stddef.h>

#include "types.h"

typedef enum {
	OP_ADD,
	OP_SUB,
	OP_MUL,
	OP_DIV,
	OP_LSSR,
	OP_LSSREQL,
	OP_GRTR,
	OP_GRTREQL,
	OP_EQL,
	OP_NEQL,
	OP_UNARY_PLUS,
	OP_UNARY_MINUS,
	OP_NOT,
	OP_AND,
	OP_OR
} OperatorType;

typedef enum {
	// programova struktura
	NODE_PROGRAM,
	NODE_FUNCTION,
	NODE_BLOCK,
	NODE_DECLARATION,
	NODE_ASSIGNMENT,
	NODE_IF,
	NODE_WHILE,
	NODE_RETURN,
	NODE_EXPRESSION,  // vyraz pouzity jako samostatny prikaz, for example
					  // print();
	// vyrrazy
	NODE_BINARY_OP,
	NODE_UNARY_OP,
	NODE_LITERAL,
	NODE_IDENTIFIER,
	NODE_FUNCTION_CALL,

} KindOfNode;

typedef struct ASTNode ASTNode;

typedef struct {
	ASTNode** items;
	size_t size;
	size_t capacity;
} Nodelist;

typedef struct {
	char* name;
	DataType type;
} Parameter;

struct ASTNode {
	DataType dataType;
	KindOfNode kind;
	int lineNum;

	// AI (Claude): Navrh struktury unionu pro AST
	// Prompt (priblizne zneni): "Navrhni mi strukturu unionu pro uzly AST,
	// která bude obsahovat všechny možné typy uzlů."
	union {
		// struktura
		struct {
			OperatorType op;
			ASTNode* left;
			ASTNode* right;
		} binaryOp;
		struct {
			OperatorType op;
			ASTNode* operand;
		} unaryOp;
		struct {
			union {
				int intValue;
				double doubleValue;
				char* stringValue;
				bool boolValue;
			} value;
		} literal;
		struct {
			char* name;
		} identifier;
		struct {
			char* name;
			Nodelist args;
			bool isMember;
		} functionCall;
		// prrikazy
		struct {
			Nodelist functions;
		} program;
		struct {
			char* name;
			Parameter* params;
			size_t paramCount;
			bool isMain;
			DataType returnType;
			ASTNode* body;
		} function;
		struct {
			Nodelist statements;
		} block;
		struct {
			char* name;
			DataType declaredType;
			ASTNode* initExpression;
			bool isVar;
		} declaration;
		struct {
			char* name;
			ASTNode* expression;
		} assignment;
		struct {
			ASTNode* condition;
			ASTNode* thenBlock;
			ASTNode* elseBlock;
		} ifStatement;	// elseBlock muze byt null
		struct {
			ASTNode* condition;
			ASTNode* body;
		} whileStatement;
		struct {
			ASTNode* expression;
		} returnStatement;	// expression muze byt null
		struct {
			ASTNode* expression;
		} expressionStatement;
	};
};

ASTNode* create_ast_node(KindOfNode kind, int lineNum);
void nodelist_init(Nodelist* list);
void nodelist_add(Nodelist* list, ASTNode* node);
void node_free(ASTNode* node);

#endif
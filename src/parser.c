/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Petr Novák (xnovakp02)
 */

#include "parser.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "token.h"

bool expression_start(enum TType type);
ASTNode* expression(Parser* parser);

void function_rest(Parser* parser, Nodelist* list);
void prolog(Parser* parser);
ASTNode* program(Parser* parser);
ASTNode* function(Parser* parser);
bool main_opt(Parser* parser);
DataType return_type_opt(Parser* parser);
void main_neterm(Parser* parser);
void newline_opt(Parser* parser);
void parameters(Parser* parser, ASTNode* funcNode);
void parameter_rest(Parser* parser, ASTNode* funcNode);
void parameter_after_comma(Parser* parser, ASTNode* funcNode);
void parameter(Parser* parser, ASTNode* funcNode);
DataType type(Parser* parser);
ASTNode* function_body(Parser* parser);
ASTNode* block(Parser* parser);
void block_statement(Parser* parser, Nodelist* list);
void block_statement_rest(Parser* parser, Nodelist* list);
void simple_line(Parser* parser, Nodelist* list);
void simple_statement_rest(Parser* parser, Nodelist* list);
ASTNode* declaration_var(Parser* parser);
bool var_kind(Parser* parser);
DataType type_opt(Parser* parser);
ASTNode* return_statement(Parser* parser);
ASTNode* expression_opt(Parser* parser);
ASTNode* if_statement(Parser* parser);
ASTNode* while_statement(Parser* parser);
ASTNode* simple_statement(Parser* parser);
ASTNode* assignment(Parser* parser);
ASTNode* expression_statement(Parser* parser);
ASTNode* else_opt(Parser* parser);
ASTNode* else_block(Parser* parser);
void statement_opt(Parser* parser, Nodelist* list);

void advance(Parser* parser) { parser->currentIndex++; }

void syntax_error(Parser* parser, char* message) {
	error_exit(ERR_SYNTAX, peek_at(parser, 0)->line, message);
}

Token* expect(Parser* parser, enum TType expectedType) {
	Token* lookahead = peek_at(parser, 0);

	if (lookahead->type == expectedType) {
		advance(parser);
		return lookahead;
	}

	syntax_error(parser, "unexpected token");
	return NULL;
}

Token* peek_at(Parser* parser, size_t offset) {
	size_t index = parser->currentIndex + offset;

	if (index >= parser->tokens->size) {
		return &parser->tokens->token[parser->tokens->size - 1];
	} else {
		return &parser->tokens->token[index];
	}
}

// 1. prolog
void prolog(Parser* parser) {
	expect(parser, TOKEN_IMPORT);
	Token* iden = expect(parser, TOKEN_IDENTIFIER);
	if (strcmp(iden->tokenData.string, "ifj26") != 0) {
		syntax_error(parser, "bad import");
	}
	expect(parser, TOKEN_DOT);
	expect(parser, TOKEN_MUL);
}

// 2. program
ASTNode* program(Parser* parser) {
	ASTNode* node = create_ast_node(NODE_PROGRAM, peek_at(parser, 0)->line);
	nodelist_init(&node->program.functions);
	prolog(parser);
	expect(parser, TOKEN_NEWLINE);
	function_rest(parser, &node->program.functions);
	expect(parser, TOKEN_EOF);
	return node;
}

// 3, 4. function_rest
void function_rest(Parser* parser, Nodelist* list) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_MAIN:
		case TOKEN_DEF:
			nodelist_add(list, function(parser));
			function_rest(parser, list);
			break;
		case TOKEN_EOF:

			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

// 5. function
ASTNode* function(Parser* parser) {
	ASTNode* node = create_ast_node(NODE_FUNCTION, peek_at(parser, 0)->line);
	node->function.isMain = main_opt(parser);
	expect(parser, TOKEN_DEF);
	node->function.name =
		strdup(expect(parser, TOKEN_IDENTIFIER)->tokenData.string);
	if (node->function.name == NULL) {
		error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
	}
	expect(parser, TOKEN_LPAREN);
	parameters(parser, node);
	expect(parser, TOKEN_RPAREN);
	node->function.returnType = return_type_opt(parser);
	expect(parser, TOKEN_ASSIGN);
	node->function.body = function_body(parser);
	return node;
}

// 6, 7. main_opt
bool main_opt(Parser* parser) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_MAIN:
			main_neterm(parser);  // jedna se o neterminal(main), ktery se vola
								  // main_neterm, protoze main je klicove slovo
			return true;
		case TOKEN_DEF:
			return false;
		default:
			syntax_error(parser, "unexpected token");
			return false;  // jen kvuli warningu, tato line by se nikdy nemela
						   // vykonat
	}
}

// 8, 9. return_type_opt
DataType return_type_opt(Parser* parser) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_COLON:
			expect(parser, TOKEN_COLON);
			DataType datType = type(parser);
			return datType;
		case TOKEN_ASSIGN:
			return DATA_UNKNOWN;

		default:
			syntax_error(parser, "unexpected token");
			return DATA_UNKNOWN;
	}
}

// 10. main_neterm
void main_neterm(Parser* parser) {
	expect(parser, TOKEN_MAIN);
	newline_opt(parser);
}

// 11, 12. newline_opt
void newline_opt(Parser* parser) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_NEWLINE:
			expect(parser, TOKEN_NEWLINE);
			break;
		case TOKEN_DEF:
			break;

		default:
			syntax_error(parser, "unexpected token");
	}
}

// 13, 14. parameters
void parameters(Parser* parser, ASTNode* funcNode) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_IDENTIFIER:
			parameter(parser, funcNode);
			parameter_rest(parser, funcNode);
			break;
		case TOKEN_RPAREN:
			break;

		default:
			syntax_error(parser, "unexpected token");
	}
}

// 15, 16. parameter_rest
void parameter_rest(Parser* parser, ASTNode* funcNode) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_COMMA:
			expect(parser, TOKEN_COMMA);
			parameter_after_comma(parser, funcNode);
			break;
		case TOKEN_RPAREN:
			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

// 17, 18. parameter_after_comma
void parameter_after_comma(Parser* parser, ASTNode* funcNode) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_IDENTIFIER:
			parameter(parser, funcNode);
			parameter_rest(parser, funcNode);
			break;
		case TOKEN_RPAREN:
			if (newline_before_current(parser) == false) {
				syntax_error(parser, "trailing comma without newline");
			}
			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

// 19. parameter
void parameter(Parser* parser, ASTNode* funcNode) {
	Token* idenName = expect(parser, TOKEN_IDENTIFIER);
	expect(parser, TOKEN_COLON);
	DataType datType = type(parser);
	Parameter* tmp =
		realloc(funcNode->function.params,
				(funcNode->function.paramCount + 1) * sizeof(Parameter));
	if (tmp == NULL) {
		error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
	}
	funcNode->function.params = tmp;
	funcNode->function.params[funcNode->function.paramCount].name =
		strdup(idenName->tokenData.string);
	if (funcNode->function.params[funcNode->function.paramCount].name == NULL) {
		error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
	}
	funcNode->function.params[funcNode->function.paramCount].type = datType;
	funcNode->function.paramCount++;
}

// 20, 21, 22, 23, 55. type
DataType type(Parser* parser) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_INT:
			expect(parser, TOKEN_INT);
			return DATA_INT;
		case TOKEN_DOUBLE:
			expect(parser, TOKEN_DOUBLE);
			return DATA_DOUBLE;
		case TOKEN_STRING:
			expect(parser, TOKEN_STRING);
			return DATA_STRING;
		case TOKEN_UNIT:
			expect(parser, TOKEN_UNIT);
			return DATA_UNIT;
		case TOKEN_BOOLEAN:
			expect(parser, TOKEN_BOOLEAN);
			return DATA_BOOL;
		default:
			syntax_error(parser, "unexpected token");
			return DATA_UNKNOWN;  // zase kvuli warningu, ale tato line by se
								  // nikdy nemela vykonat
	}
}

// 24, 25. function_body
ASTNode* function_body(Parser* parser) {
	if (peek_at(parser, 0)->type == TOKEN_NEWLINE) {
		return block(parser);
	} else if (expression_start(peek_at(parser, 0)->type) == true) {
		ASTNode* node1 = create_ast_node(NODE_BLOCK, peek_at(parser, 0)->line);
		nodelist_init(&node1->block.statements);
		ASTNode* node2 =
			create_ast_node(NODE_EXPRESSION, peek_at(parser, 0)->line);
		node2->expressionStatement.expression = expression(parser);
		nodelist_add(&node1->block.statements, node2);
		expect(parser, TOKEN_NEWLINE);

		return node1;
	} else {
		syntax_error(parser, "unexpected token");
		return NULL;
	}
}

bool expression_start(enum TType type) {
	switch (type) {
		case TOKEN_IDENTIFIER:
		case TOKEN_INT_LITERAL:
		case TOKEN_DOUBLE_LITERAL:
		case TOKEN_STRING_LITERAL:
		case TOKEN_LPAREN:
		case TOKEN_MINUS:
		case TOKEN_PLUS:
		case TOKEN_TRUE:
		case TOKEN_FALSE:
		case TOKEN_NOT:
			return true;
		default:
			return false;
	}
}

bool expression_end(enum TType type) {
	switch (type) {
		case TOKEN_NEWLINE:
		case TOKEN_SEMICOL:
		case TOKEN_THEN:
		case TOKEN_DO:
		case TOKEN_EOF:
			return true;
		default:
			return false;
	}
}

// vyrazy uz zpracovava precedencni analyza
ASTNode* expression(Parser* parser) { return preceden_analyze(parser); }

// 26. block
ASTNode* block(Parser* parser) {
	ASTNode* node = create_ast_node(NODE_BLOCK, peek_at(parser, 0)->line);
	nodelist_init(&node->block.statements);
	expect(parser, TOKEN_NEWLINE);
	expect(parser, TOKEN_INDENT);
	block_statement(parser, &node->block.statements);
	block_statement_rest(parser, &node->block.statements);
	expect(parser, TOKEN_DEDENT);

	return node;
}

// 27, 28. block_statement_rest
void block_statement_rest(Parser* parser, Nodelist* list) {
	enum TType type = peek_at(parser, 0)->type;
	switch (peek_at(parser, 0)->type) {
		case TOKEN_DEDENT:
			break;

		default:
			if (expression_start(peek_at(parser, 0)->type) == true ||
				type == TOKEN_VAR || type == TOKEN_VAL || type == TOKEN_IF ||
				type == TOKEN_WHILE || type == TOKEN_RETURN) {
				block_statement(parser, list);
				block_statement_rest(parser, list);
			} else {
				syntax_error(parser, "unexpected token");
			}
	}
}

// 29, 30, 31. block_statement
void block_statement(Parser* parser, Nodelist* list) {
	enum TType type = peek_at(parser, 0)->type;
	switch (peek_at(parser, 0)->type) {
		case TOKEN_IF: {
			ASTNode* node = if_statement(parser);
			nodelist_add(list, node);
			break;
		}
		case TOKEN_WHILE: {
			ASTNode* node = while_statement(parser);
			nodelist_add(list, node);
			break;
		}
		default:
			if (type == TOKEN_PLUS || type == TOKEN_MINUS ||
				type == TOKEN_NOT) {
				syntax_error(parser, "line cannot start with unary operator");
			}

			if (expression_start(peek_at(parser, 0)->type) == true ||
				type == TOKEN_VAR || type == TOKEN_VAL ||
				type == TOKEN_RETURN) {
				simple_line(parser, list);
			} else {
				syntax_error(parser, "unexpected token");
			}
	}
}

// 32. simple_line
void simple_line(Parser* parser, Nodelist* list) {
	ASTNode* node = simple_statement(parser);
	nodelist_add(list, node);
	simple_statement_rest(parser, list);
	expect(parser, TOKEN_NEWLINE);
}

// 33, 34. simple_statement_rest
void simple_statement_rest(Parser* parser, Nodelist* list) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_SEMICOL: {
			expect(parser, TOKEN_SEMICOL);
			statement_opt(parser, list);
			break;
		}
		case TOKEN_NEWLINE:
			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

// 35. declaration_var
ASTNode* declaration_var(Parser* parser) {
	ASTNode* node = create_ast_node(NODE_DECLARATION, peek_at(parser, 0)->line);
	node->declaration.isVar = var_kind(parser);
	node->declaration.name =
		strdup(expect(parser, TOKEN_IDENTIFIER)->tokenData.string);
	if (node->declaration.name == NULL) {
		error_exit(ERR_INTERNAL, 0,
				   "Memory allocation failed");	 // strdup vola malloc interne,
												 // musime zkontrolovat
	}
	node->declaration.declaredType = type_opt(parser);
	expect(parser, TOKEN_ASSIGN);
	node->declaration.initExpression = expression(parser);

	return node;
}

// 36,37. var_kind
bool var_kind(Parser* parser) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_VAR:
			expect(parser, TOKEN_VAR);
			return true;
		case TOKEN_VAL:
			expect(parser, TOKEN_VAL);
			return false;
		default:
			syntax_error(parser, "unexpected token");
			return false;  // zase kvuli warningu, ale tato line by se nikdy
						   // nemela vykonat
	}
}

// 38, 39. type_opt
DataType type_opt(Parser* parser) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_COLON:
			expect(parser, TOKEN_COLON);
			return type(parser);
		case TOKEN_ASSIGN:
			return DATA_UNKNOWN;
			break;
		default:
			syntax_error(parser, "unexpected token");
			return DATA_UNKNOWN;  // zase kvuli warningu, ale tato line by se
								  // nikdy nemela vykonat
	}
}

// 40. return_statement
ASTNode* return_statement(Parser* parser) {
	ASTNode* node = create_ast_node(NODE_RETURN, peek_at(parser, 0)->line);
	expect(parser, TOKEN_RETURN);
	node->returnStatement.expression = expression_opt(parser);
	return node;
}

// 41, 42. expression_opt
ASTNode* expression_opt(Parser* parser) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_SEMICOL:
		case TOKEN_NEWLINE:
			return NULL;

		default:
			if (expression_start(peek_at(parser, 0)->type) == true) {
				return expression(parser);
			} else {
				syntax_error(parser, "unexpected token");
				return NULL;
			}
	}
}

// 43. if_statement
ASTNode* if_statement(Parser* parser) {
	ASTNode* node = create_ast_node(NODE_IF, peek_at(parser, 0)->line);
	expect(parser, TOKEN_IF);
	node->ifStatement.condition = expression(parser);
	expect(parser, TOKEN_THEN);
	node->ifStatement.thenBlock = block(parser);
	node->ifStatement.elseBlock = else_opt(parser);
	return node;
}

// 44. while_statement
ASTNode* while_statement(Parser* parser) {
	ASTNode* node = create_ast_node(NODE_WHILE, peek_at(parser, 0)->line);
	expect(parser, TOKEN_WHILE);
	node->whileStatement.condition = expression(parser);
	expect(parser, TOKEN_DO);
	node->whileStatement.body = block(parser);
	return node;
}

// 45, 46, 47, 48. simple_statement
ASTNode* simple_statement(Parser* parser) {
	switch (peek_at(parser, 0)->type) {
		case TOKEN_VAR:
		case TOKEN_VAL:
			return declaration_var(parser);
		case TOKEN_IDENTIFIER:
			if (peek_at(parser, 1)->type == TOKEN_ASSIGN) {
				return assignment(parser);
			} else {
				return expression_statement(parser);
			}
		case TOKEN_RETURN:
			return return_statement(parser);
		default:
			if (expression_start(peek_at(parser, 0)->type) == true) {
				return expression_statement(parser);
			} else {
				syntax_error(parser, "unexpected token");
				return NULL;
			}
	}
}

// 49. assignment
ASTNode* assignment(Parser* parser) {
	ASTNode* node = create_ast_node(NODE_ASSIGNMENT, peek_at(parser, 0)->line);
	node->assignment.name =
		strdup(expect(parser, TOKEN_IDENTIFIER)->tokenData.string);
	if (node->assignment.name == NULL) {
		error_exit(ERR_INTERNAL, 0,
				   "Memory allocation failed");	 // strdup vola malloc
	}
	expect(parser, TOKEN_ASSIGN);
	node->assignment.expression = expression(parser);
	return node;
}

// 50. expression_statement
ASTNode* expression_statement(Parser* parser) {
	ASTNode* node = create_ast_node(NODE_EXPRESSION, peek_at(parser, 0)->line);
	node->expressionStatement.expression = expression(parser);
	return node;
}

// 51, 52. else_opt
ASTNode* else_opt(Parser* parser) {
	Token* token = peek_at(parser, 0);
	switch (token->type) {
		case TOKEN_ELSE:
			expect(parser, TOKEN_ELSE);
			return else_block(parser);
		case TOKEN_VAR:
		case TOKEN_VAL:
		case TOKEN_IDENTIFIER:
		case TOKEN_RETURN:
		case TOKEN_IF:
		case TOKEN_WHILE:
		case TOKEN_DEDENT:
			return NULL;
		default:
			if (expression_start(token->type) == true) {
				return NULL;
			}
			syntax_error(parser, "unexpected token");
			return NULL;
	}
}

// 53, 54. else_block
ASTNode* else_block(Parser* parser) {
	Token* token = peek_at(parser, 0);

	switch (token->type) {
		case TOKEN_IF: {
			ASTNode* node = create_ast_node(NODE_BLOCK, token->line);
			nodelist_init(&node->block.statements);
			nodelist_add(&node->block.statements, if_statement(parser));
			return node;
		}
		case TOKEN_NEWLINE:
			return block(parser);
		default:
			syntax_error(parser, "unexpected token");
			return NULL;
	}
}

// 56, 57. statement_opt
void statement_opt(Parser* parser, Nodelist* list) {
	Token* token = peek_at(parser, 0);
	switch (token->type) {
		case TOKEN_NEWLINE:
			break;
		case TOKEN_VAR:
		case TOKEN_VAL:
		case TOKEN_IDENTIFIER:
		case TOKEN_RETURN:
			nodelist_add(list, simple_statement(parser));
			simple_statement_rest(parser, list);
			break;
		default:
			if (expression_start(token->type) == true) {
				nodelist_add(list, simple_statement(parser));
				simple_statement_rest(parser, list);
			} else {
				syntax_error(parser, "unexpected token");
			}
	}
}

bool newline_before_current(Parser* parser) {
	Token* currentToken = peek_at(parser, 0);
	if (currentToken->line >
		parser->tokens->token[parser->currentIndex - 1].line) {
		return true;
	}
	return false;
}

ASTNode* parse(TokenArray* tokens) {
	Parser parser;
	parser.tokens = tokens;
	parser.currentIndex = 0;
	return program(&parser);
}

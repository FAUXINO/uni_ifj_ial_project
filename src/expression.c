#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "parser.h"
#include "zasobnik.h"

void preceden_reduce(Parser* parser, TStack* stack);
ASTNode* preceden_function_call(Parser* parser);
bool is_term(enum TType type);
OperatorType token_to_operator(enum TType type);
ASTNode* preceden_term_node(Token* token);
ASTNode* preceden_unit_literal(Parser* parser);
ASTNode* preceden_argument(Parser* parser);
static const char* preceden_member_to_fce(const char* member);

typedef enum {
	PRECEDEN_UNARY,
	PRECEDEN_MUL_DIV,
	PRECEDEN_ADD_SUB,
	PRECEDEN_REL,
	PRECEDEN_EQ,
	PRECEDEN_LPAREN,
	PRECEDEN_RPAREN,
	PRECEDEN_ID,
	PRECEDEN_AND,
	PRECEDEN_OR,
	PRECEDEN_NOT,
	PRECEDEN_DOT,
	PRECEDEN_STACK_BOTTOM,	// konec zasobniku a konec vyrazu na vstupu
} PrecedenIndex;

typedef enum { ITEM_TERMINAL, ITEM_NETERMINAL, ITEM_MARK } PrecedenItemType;

static const char precTable[13][13] = {
	//  u+-  */   +-   rel  eq   (    )    id   &&   ||   !  dot  $
	{'<', '>', '>', '>', '>', '<', '>', '<', '>', '>', '<', '<', '>'},	// u+-
	{'<', '>', '>', '>', '>', '<', '>', '<', '>', '>', '<', '<', '>'},	// */
	{'<', '<', '>', '>', '>', '<', '>', '<', '>', '>', '<', '<', '>'},	// +-
	{'<', '<', '<', '_', '>', '<', '>', '<', '>', '>', '<', '<', '>'},	// rel
	{'<', '<', '<', '<', '_', '<', '>', '<', '>', '>', '<', '<', '>'},	// eq
	{'<', '<', '<', '<', '<', '<', '=', '<', '<', '<', '<', '<', '_'},	// (
	{'_', '>', '>', '>', '>', '_', '>', '_', '>', '>', '_', '>', '>'},	// )
	{'_', '>', '>', '>', '>', '_', '>', '_', '>', '>', '_', '>', '>'},	// id
	{'<', '<', '<', '<', '<', '<', '>', '<', '>', '>', '<', '<', '>'},	// &&
	{'<', '<', '<', '<', '<', '<', '>', '<', '<', '>', '<', '<', '>'},	// ||
	{'<', '>', '>', '>', '>', '<', '>', '<', '>', '>', '<', '<', '>'},	// !
	{'_', '_', '_', '_', '_', '_', '_', '=', '_', '_', '_', '_', '_'},	// dot
	{'<', '<', '<', '<', '<', '<', '_', '<', '<', '<', '<', '<', 'D'},	// $
};

typedef struct {
	PrecedenItemType type;
	PrecedenIndex index;
	Token* token;
	ASTNode* node;
} PrecedenItem;

// help funkce pro zasobnik
void preceden_push(TStack* stack, PrecedenItemType type, PrecedenIndex index,
				   Token* token, ASTNode* node) {
	TData data;
	PrecedenItem* item = malloc(sizeof(PrecedenItem));
	if (item == NULL) {
		error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
	}
	item->type = type;
	item->index = index;
	item->token = token;
	item->node = node;
	data.ptr = item;
	Push(stack, data);
}

PrecedenItem* preceden_top_terminal(TStack* stack) {
	TSElem* elem = stack->top;
	while (elem != NULL) {
		PrecedenItem* item =
			(PrecedenItem*)
				elem->data.ptr;	 // data.ptr je void, musime pretypovat kvuli
								 // pristupu k polozkam
		if (item->type == ITEM_TERMINAL)
			return item;
		else
			elem = elem->next;
	}
	return NULL;
}

void preceden_insert_mark(TStack* stack) {
	TSElem* elem = stack->top;
	TSElem* prev = NULL;

	while (elem != NULL) {
		PrecedenItem* item = (PrecedenItem*)elem->data.ptr;
		if (item->type == ITEM_TERMINAL) {
			break;
		} else {
			prev = elem;
			elem = elem->next;
		}
	}

	PrecedenItem* mark = malloc(sizeof(PrecedenItem));
	if (mark == NULL) {
		error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
	}
	mark->type = ITEM_MARK;
	mark->index = 0;
	mark->token = NULL;
	mark->node = NULL;

	if (prev == NULL) {
		TData data;
		data.ptr = mark;
		Push(stack, data);
	} else {
		TSElem* newElem = malloc(sizeof(TSElem));
		if (newElem == NULL) {
			error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
		}
		newElem->data.ptr = mark;
		newElem->next = elem;
		prev->next = newElem;
	}
}

void preceden_dispose(TStack* stack) {
	while (!IsEmpty(stack)) {
		free(Top(stack).ptr);
		Pop(stack);
	}
}

PrecedenIndex token_to_preceden(enum TType type) {
	switch (type) {
		case TOKEN_MUL:
		case TOKEN_DIV:
			return PRECEDEN_MUL_DIV;
			break;
		case TOKEN_PLUS:
		case TOKEN_MINUS:
			return PRECEDEN_ADD_SUB;
			break;
		case TOKEN_LSSR:
		case TOKEN_LSSREQL:
		case TOKEN_GRTR:
		case TOKEN_GRTREQL:
			return PRECEDEN_REL;
			break;
		case TOKEN_EQL:
		case TOKEN_NEQL:
			return PRECEDEN_EQ;
			break;
		case TOKEN_LPAREN:
			return PRECEDEN_LPAREN;
			break;
		case TOKEN_RPAREN:
			return PRECEDEN_RPAREN;
			break;
		case TOKEN_IDENTIFIER:
		case TOKEN_INT_LITERAL:
		case TOKEN_DOUBLE_LITERAL:
		case TOKEN_STRING_LITERAL:
		case TOKEN_TRUE:
		case TOKEN_FALSE:
			return PRECEDEN_ID;
			break;
		case TOKEN_AND:
			return PRECEDEN_AND;
			break;
		case TOKEN_OR:
			return PRECEDEN_OR;
			break;
		case TOKEN_NOT:
			return PRECEDEN_NOT;
			break;
		case TOKEN_DOT:
			return PRECEDEN_DOT;
			break;
		default:
			return PRECEDEN_STACK_BOTTOM;
			break;
	}
}

ASTNode* preceden_analyze(Parser* parser) {
	TStack stack;
	InitStack(&stack);
	preceden_push(&stack, ITEM_TERMINAL, PRECEDEN_STACK_BOTTOM, NULL,
				  NULL);  // dollar na dno

	bool done = false;
	bool expectedOperand = true;
	ASTNode* result = NULL;
	int parenNesting = 0;  // pocitadlo zavorek
	while (!done) {
		PrecedenItem* topTerm = preceden_top_terminal(&stack);
		Token* token = peek_at(parser, 0);
		PrecedenIndex input = token_to_preceden(token->type);
		if(input == PRECEDEN_RPAREN && parenNesting == 0)
		{
			input = PRECEDEN_STACK_BOTTOM;
		}
		if (input == PRECEDEN_ADD_SUB && expectedOperand) {
			input = PRECEDEN_UNARY;
		}

		if(token->type == TOKEN_IDENTIFIER && peek_at(parser, 1)->type == TOKEN_LPAREN)
		{
			if(precTable[topTerm->index][PRECEDEN_ID] != '<')
			{
				syntax_error(parser, "unexpected function call");
			}
			ASTNode *funcNode = preceden_function_call(parser);
			preceden_insert_mark(&stack);
			preceden_push(&stack, ITEM_TERMINAL, PRECEDEN_ID, token, funcNode);
			expectedOperand = false;
			continue;
		}

		switch (precTable[topTerm->index][input]) {
			case '<':
				preceden_insert_mark(&stack);
				preceden_push(&stack, ITEM_TERMINAL, input, token, NULL);
				if (input == PRECEDEN_LPAREN) {
					parenNesting++;
				} else if (input == PRECEDEN_RPAREN) {
					parenNesting--;
				}
				advance(parser);
				if (input == PRECEDEN_ID || input == PRECEDEN_RPAREN) {
					expectedOperand = false;
				} else {
					expectedOperand = true;
				}
				break;
			case '=':
				preceden_push(&stack, ITEM_TERMINAL, input, token, NULL);
				if (input == PRECEDEN_LPAREN) {
					parenNesting++;
				} else if (input == PRECEDEN_RPAREN) {
					parenNesting--;
				}
				advance(parser);
				if (input == PRECEDEN_ID || input == PRECEDEN_RPAREN) {
					expectedOperand = false;
				} else {
					expectedOperand = true;
				}
				break;
			case '>':
				preceden_reduce(parser, &stack);
				break;
			case 'D': {
				PrecedenItemType topItem =
					((PrecedenItem*)Top(&stack).ptr)->type;
				if (topItem == ITEM_NETERMINAL) {
					done = true;
					result = ((PrecedenItem*)Top(&stack).ptr)->node;
				} else {
					syntax_error(parser, "invalid expression");
				}
				break;
			}
			default:
				syntax_error(parser, "unexpected token");
				break;
		}
	}

	preceden_dispose(&stack);
	return result;
}

bool precenden_is_operator(PrecedenIndex index) {
	return index == PRECEDEN_MUL_DIV || index == PRECEDEN_ADD_SUB ||
		   index == PRECEDEN_REL || index == PRECEDEN_EQ ||
		   index == PRECEDEN_AND || index == PRECEDEN_OR;
}

void preceden_reduce(Parser* parser, TStack* stack) {
	int i = 0;
	PrecedenItem* arr[3];  // maximalne 3 polozky na redukci, jinak chyba
	while (true) {
		PrecedenItem* item = (PrecedenItem*)Top(stack).ptr;
		Pop(stack);
		if (item->type == ITEM_MARK) {
			free(item);
			break;
		} else if (i == 3) {
			syntax_error(parser, "too many items to reduce");
		}

		arr[i] = item;
		i++;
	}

	ASTNode* newNode = NULL;
	if (i == 1 && arr[0]->type == ITEM_TERMINAL &&
		arr[0]->index == PRECEDEN_ID)  // rule 14
	{
		if(arr[0]->node != NULL)
		{
			newNode = arr[0]->node;
		}
		else
		{
			newNode = preceden_term_node(arr[0]->token);
		}
		
	} else if (i == 3 && arr[2]->type == ITEM_NETERMINAL &&
			   arr[1]->index == PRECEDEN_DOT &&
			   arr[0]->index == PRECEDEN_ID)  // rule 19
	{
		if (arr[0]->token->type != TOKEN_IDENTIFIER) {
			syntax_error(parser, "expected member name after dot");
		}
		newNode = create_ast_node(NODE_FUNCTION_CALL, arr[1]->token->line);
		newNode->functionCall.name =
			strdup(preceden_member_to_fce(arr[0]->token->TokenData.string));
		if (newNode->functionCall.name == NULL) {
			error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
		}
		nodelist_init(&newNode->functionCall.args);
		nodelist_add(&newNode->functionCall.args, arr[2]->node);
	} else if (i == 3 && arr[2]->type == ITEM_NETERMINAL &&
			   arr[1]->type == ITEM_TERMINAL &&
			   precenden_is_operator(arr[1]->index) &&
			   arr[0]->type == ITEM_NETERMINAL)	 // rule 3-12, 16-17
	{
		newNode = create_ast_node(NODE_BINARY_OP, arr[1]->token->line);
		newNode->binaryOp.left = arr[2]->node;
		newNode->binaryOp.right = arr[0]->node;
		newNode->binaryOp.op = token_to_operator(arr[1]->token->type);
	} else if (i == 3 && arr[2]->index == PRECEDEN_LPAREN &&
			   arr[1]->type == ITEM_NETERMINAL &&
			   arr[0]->index == PRECEDEN_RPAREN)  // rule 13
	{
		newNode = arr[1]->node;
	} else if (i == 2 &&
			   (arr[1]->index == PRECEDEN_UNARY ||
				arr[1]->index == PRECEDEN_NOT) &&
			   arr[0]->type == ITEM_NETERMINAL &&
			   arr[1]->type == ITEM_TERMINAL)  // rule 1-2, 18
	{
		newNode = create_ast_node(NODE_UNARY_OP, arr[1]->token->line);
		newNode->unaryOp.operand = arr[0]->node;
		if (arr[1]->token->type == TOKEN_MINUS) {
			newNode->unaryOp.op = OP_UNARY_MINUS;
		} else if (arr[1]->token->type == TOKEN_NOT) {
			newNode->unaryOp.op = OP_NOT;
		} else {
			newNode->unaryOp.op = OP_UNARY_PLUS;
		}

	} else if (i == 2 && arr[1]->index == PRECEDEN_LPAREN &&
			   arr[0]->index == PRECEDEN_RPAREN)  // rule 15
	{
		newNode = create_ast_node(NODE_LITERAL, arr[1]->token->line);
		newNode->dataType = DATA_UNIT;
	} else {
		syntax_error(parser, "invalid reduction");
	}

	for (int j = 0; j < i; j++) {
		free(arr[j]);
	}

	preceden_push(stack, ITEM_NETERMINAL, 0, NULL, newNode);
}

bool is_term(enum TType type) {
	return type == TOKEN_IDENTIFIER || type == TOKEN_INT_LITERAL ||
		   type == TOKEN_DOUBLE_LITERAL || type == TOKEN_STRING_LITERAL ||
		   type == TOKEN_TRUE || type == TOKEN_FALSE;
}

ASTNode* preceden_function_call(Parser* parser) {
	Token* token = expect(parser, TOKEN_IDENTIFIER);
	expect(parser, TOKEN_LPAREN);

	ASTNode* funcNode = create_ast_node(NODE_FUNCTION_CALL, token->line);
	funcNode->functionCall.name = strdup(token->TokenData.string);
	if (funcNode->functionCall.name == NULL) {
		error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
	}
	nodelist_init(&funcNode->functionCall.args);

	if (peek_at(parser, 0)->type == TOKEN_RPAREN) {
		expect(parser, TOKEN_RPAREN);
		return funcNode;
	}

	// AI (Claude): kostra cteni args funkce, pres preceden_argument(prvni
	// argument a smycka pres carky) Kontrola koncove carky dopsana rucne
	// Prompt: "Uprav cteni argumentu v preceden_function_call tak, aby
	// pouzivalo prcden_argument"
	nodelist_add(&funcNode->functionCall.args, preceden_argument(parser));

	while (peek_at(parser, 0)->type == TOKEN_COMMA) {
		advance(parser);
		if (peek_at(parser, 0)->type == TOKEN_RPAREN) {
			if (newline_before_current(parser)) {
				break;
			} else {
				syntax_error(parser, "expected argument after comma");
			}
		}
		nodelist_add(&funcNode->functionCall.args, preceden_argument(parser));
	}

	expect(parser, TOKEN_RPAREN);
	return funcNode;
}

ASTNode* preceden_term_node(Token* token) {
	switch (token->type) {
		case TOKEN_IDENTIFIER: {
			ASTNode* node = create_ast_node(NODE_IDENTIFIER, token->line);
			node->identifier.name = strdup(token->TokenData.string);
			if (node->identifier.name == NULL) {
				error_exit(
					ERR_INTERNAL, 0,
					"Memory allocation failed");  // strdup vola malloc interne,
												  // musime zkontrolovat
			}
			return node;
		}
		case TOKEN_INT_LITERAL: {
			ASTNode* node = create_ast_node(NODE_LITERAL, token->line);
			node->dataType = DATA_INT;
			node->literal.value.intValue = token->TokenData.int_lit;
			return node;
		}
		case TOKEN_DOUBLE_LITERAL: {
			ASTNode* node = create_ast_node(NODE_LITERAL, token->line);
			node->dataType = DATA_DOUBLE;
			node->literal.value.doubleValue = token->TokenData.double_lit;
			return node;
		}
		case TOKEN_STRING_LITERAL: {
			ASTNode* node = create_ast_node(NODE_LITERAL, token->line);
			node->dataType = DATA_STRING;
			node->literal.value.stringValue = strdup(token->TokenData.string);
			if (node->literal.value.stringValue == NULL) {
				error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
			}
			return node;
		}
		case TOKEN_TRUE:
		case TOKEN_FALSE: {
			ASTNode* node = create_ast_node(NODE_LITERAL, token->line);
			node->dataType = DATA_BOOL;
			if (token->type == TOKEN_TRUE) {
				node->literal.value.boolValue = true;
			} else {
				node->literal.value.boolValue = false;
			}
			return node;
		}
		default:
			error_exit(ERR_INTERNAL, 0, "Invalid token type for term node");
			return NULL;  // kvuli warningu, ale nikdy by se nemelo dostat sem
	}
}

OperatorType token_to_operator(enum TType type) {
	switch (type) {
		case TOKEN_PLUS:
			return OP_ADD;
		case TOKEN_MINUS:
			return OP_SUB;
		case TOKEN_MUL:
			return OP_MUL;
		case TOKEN_DIV:
			return OP_DIV;
		case TOKEN_LSSR:
			return OP_LSSR;
		case TOKEN_LSSREQL:
			return OP_LSSREQL;
		case TOKEN_GRTR:
			return OP_GRTR;
		case TOKEN_GRTREQL:
			return OP_GRTREQL;
		case TOKEN_EQL:
			return OP_EQL;
		case TOKEN_NEQL:
			return OP_NEQL;
		case TOKEN_AND:
			return OP_AND;
		case TOKEN_OR:
			return OP_OR;
		default:
			error_exit(ERR_INTERNAL, 0, "Invalid token type for operator");
			return 0;  // kvuli warningu, ale nikdy by se nemelo dostat sem
	}
}

ASTNode* preceden_unit_literal(Parser* parser) {
	if (peek_at(parser, 0)->type == TOKEN_LPAREN &&
		peek_at(parser, 1)->type == TOKEN_RPAREN) {
		ASTNode* node = create_ast_node(NODE_LITERAL, peek_at(parser, 0)->line);
		node->dataType = DATA_UNIT;
		advance(parser);
		advance(parser);
		return node;
	} else {
		return NULL;
	}
}

static const char* preceden_member_to_fce(const char* member) {
	if (strcmp(member, "toString") == 0) {
		return "toStr";
	} else if (strcmp(member, "toInt") == 0) {
		return "toInt";
	} else if (strcmp(member, "floor") == 0) {
		return "$floor";
	} else if (strcmp(member, "length") == 0) {
		return "strLength";
	}
	return member;
}

//argumenty uz cele zpracovava reduce
ASTNode* preceden_argument(Parser* parser) {
	return preceden_analyze(parser);
}

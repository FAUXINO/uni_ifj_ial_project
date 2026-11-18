#include "semantic.h"

#include <stdlib.h>
#include <string.h>

#include "error.h"

static ASTNode* current_function = NULL;
static ASTNode* current_program = NULL;
static int* function_state = NULL;
static void semantic_check_block(ASTNode* block, SymTable* st);
static void semantic_check_statement(ASTNode* statement, SymTable* st);
static DataType semantic_check_expression(ASTNode* expr, SymTable* st);
static bool is_numeric(DataType type);
static DataType arithmetic_result(DataType left, DataType right, int line);
static DataType semantic_check_identifier(ASTNode* expression, SymTable* st);
static DataType semantic_check_binary_op(ASTNode* expression, SymTable* st);
static DataType semantic_check_unary_op(ASTNode* expression, SymTable* st);
static bool is_assignable(DataType target, DataType source);
static void semantic_check_assignment(ASTNode* assignment, SymTable* st);
static void semantic_check_declaration(ASTNode* declaration, SymTable* st);
static void semantic_check_scoped_block(ASTNode* block, SymTable* st);
static void semantic_check_if(ASTNode* if_statement, SymTable* st);
static void semantic_check_while(ASTNode* while_statement, SymTable* st);
static void semantic_check_return(ASTNode* return_statement, SymTable* st);
static DataType semantic_check_function_call(ASTNode* call, SymTable* st);
static DataType block_result_type(ASTNode* block);
static bool block_ends_validly(ASTNode* block, DataType declared);
static void semantic_check_function_body(ASTNode* func, SymTable* st);
static size_t find_function_index(const char* name);

static void semantic_declare_functions(ASTNode* program, SymTable* st) {
	size_t main_count = 0;
	for (size_t i = 0; i < program->program.functions.size; i++) {
		ASTNode* func = program->program.functions.items[i];
		SymFunc* sym_func = malloc(sizeof(SymFunc));
		if (sym_func == NULL) {
			error_exit(ERR_INTERNAL, func->lineNum,
					   "Alokace paměti selhala při deklaraci funkce.");
		}
		sym_func->param_count = func->function.paramCount;
		sym_func->return_type = func->function.returnType;
		sym_func->has_return_type = func->function.returnType != DATA_UNKNOWN;
		sym_func->is_builtin = false;

		if (func->function.paramCount > 0) {
			sym_func->param_types =
				malloc(func->function.paramCount * sizeof(DataType));
			if (sym_func->param_types == NULL) {
				error_exit(ERR_INTERNAL, 0,
						   "Alokace paměti selhala při deklaraci funkce.");
			}
			for (size_t j = 0; j < func->function.paramCount; j++) {
				sym_func->param_types[j] = func->function.params[j].type;
			}
		} else {
			sym_func->param_types = NULL;
		}
		if (!st_add_func(st, func->function.name, sym_func)) {
			error_exit(ERR_REDEFINITION, func->lineNum,
					   "Chyba při přidávání funkce do symbolické tabulky.");
		}

		if (func->function.isMain) {
			main_count++;
			if (main_count > 1) {
				error_exit(ERR_REDEFINITION, func->lineNum,
						   "Více než jedna funkce main.");
			}
			if (func->function.paramCount > 0) {
				error_exit(ERR_CALL, func->lineNum,
						   "Funkce main nesmí mít parametry.");
			}
			if (sym_func->has_return_type &&
				func->function.returnType != DATA_UNIT) {
				error_exit(ERR_TYPE, func->lineNum,
						   "Funkce main musí mít návratový typ Unit.");
			}
		}
	}
	if (main_count == 0) {
		error_exit(ERR_SEMANTIC_UNDEFINED, 0, "Chybí definice funkce main.");
	}
}
static void semantic_check_bodies(ASTNode* program, SymTable* st) {
	for (size_t i = 0; i < program->program.functions.size; i++) {
		ASTNode* func = program->program.functions.items[i];
		if (function_state[i] == 2) {
			continue;
		}
		semantic_check_function_body(func, st);
	}
}

static void semantic_check_block(ASTNode* block, SymTable* st) {
	for (size_t i = 0; i < block->block.statements.size; i++) {
		ASTNode* statement = block->block.statements.items[i];
		semantic_check_statement(statement, st);
	}
}
static void semantic_check_statement(ASTNode* statement, SymTable* st) {
	switch (statement->kind) {
		case NODE_DECLARATION:
			semantic_check_declaration(statement, st);
			break;
		case NODE_ASSIGNMENT:
			semantic_check_assignment(statement, st);
			break;
		case NODE_IF:
			semantic_check_if(statement, st);
			break;
		case NODE_WHILE:
			semantic_check_while(statement, st);
			break;
		case NODE_RETURN:
			semantic_check_return(statement, st);
			break;
		case NODE_EXPRESSION:
			semantic_check_expression(statement->expressionStatement.expression,
									  st);
			break;
		default:
			error_exit(ERR_INTERNAL, statement->lineNum,
					   "Neznámý typ uzlu při semantické analýze.");
	}
}

static DataType semantic_check_expression(ASTNode* expression, SymTable* st) {
	switch (expression->kind) {
		case NODE_LITERAL:
			return expression->dataType;
		case NODE_IDENTIFIER:
			return semantic_check_identifier(expression, st);
		case NODE_BINARY_OP:
			return semantic_check_binary_op(expression, st);
		case NODE_UNARY_OP:
			return semantic_check_unary_op(expression, st);
		case NODE_FUNCTION_CALL:
			return semantic_check_function_call(expression, st);
		default:
			error_exit(ERR_INTERNAL, expression->lineNum,
					   "Neznámý typ uzlu při semantické analýze.");
	}
	return DATA_UNKNOWN;
}

static bool is_numeric(DataType type) {
	return type == DATA_INT || type == DATA_DOUBLE;
}
static DataType arithmetic_result(DataType left, DataType right, int line) {
	if (!is_numeric(left) || !is_numeric(right)) {
		error_exit(ERR_TYPE, line, "Operandy musí být číselného typu.");
	}
	if (left == DATA_DOUBLE || right == DATA_DOUBLE) {
		return DATA_DOUBLE;
	}
	return DATA_INT;
}
static void semantic_check_declaration(ASTNode* declaration, SymTable* st) {
	DataType var_type =
		semantic_check_expression(declaration->declaration.initExpression, st);
	if (var_type == DATA_UNKNOWN) {
		error_exit(ERR_TYPE, declaration->lineNum,
				   "Nelze určit typ inicializačního výrazu.");
	}
	DataType declared_type = declaration->declaration.declaredType;
	if (declared_type != DATA_UNKNOWN) {
		if (!is_assignable(declared_type, var_type)) {
			error_exit(
				ERR_TYPE, declaration->lineNum,
				"Typ inicializačního výrazu neodpovídá deklarovanému typu.");
		}
		var_type = declared_type;
	}
	if (!(st_add_var(st, declaration->declaration.name, var_type,
					 declaration->declaration.isVar))) {
		error_exit(ERR_REDEFINITION, declaration->lineNum,
				   "Nelze přidat proměnnou do tabulky symbolů.");
	}
	declaration->dataType = var_type;
}

static DataType semantic_check_identifier(ASTNode* expression, SymTable* st) {
	SymVar* var = st_find_var(st, expression->identifier.name);
	if (var == NULL) {
		error_exit(ERR_SEMANTIC_UNDEFINED, expression->lineNum,
				   "Proměnná není definována.");
	} else {
		expression->dataType = var->type;
	}
	return expression->dataType;
}
static DataType semantic_check_binary_op(ASTNode* expression, SymTable* st) {
	DataType left_type =
		semantic_check_expression(expression->binaryOp.left, st);
	DataType right_type =
		semantic_check_expression(expression->binaryOp.right, st);

	switch (expression->binaryOp.op) {
		case OP_ADD:
			if (left_type == DATA_STRING && right_type == DATA_STRING) {
				expression->dataType = DATA_STRING;
			} else {
				expression->dataType = arithmetic_result(left_type, right_type,
														 expression->lineNum);
			}
			break;
		case OP_SUB:
		case OP_MUL:
		case OP_DIV:
			expression->dataType =
				arithmetic_result(left_type, right_type, expression->lineNum);
			break;
		case OP_LSSR:
		case OP_LSSREQL:
		case OP_GRTR:
		case OP_GRTREQL:
			if (!((is_numeric(left_type) && is_numeric(right_type)) ||
				  (left_type == DATA_STRING && right_type == DATA_STRING))) {
				error_exit(ERR_TYPE, expression->lineNum,
						   "Operandy musí být číselného typu nebo oba "
						   "stringy.");
			}
			expression->dataType = DATA_BOOL;
			break;
		case OP_EQL:
		case OP_NEQL:
			if (!(left_type == right_type ||
				  (is_numeric(left_type) && is_numeric(right_type)))) {
				error_exit(ERR_TYPE, expression->lineNum,
						   "Operandy musí být stejného typu.");
			}
			expression->dataType = DATA_BOOL;
			break;
		case OP_AND:
		case OP_OR:
			if (left_type != DATA_BOOL || right_type != DATA_BOOL) {
				error_exit(ERR_TYPE, expression->lineNum,
						   "Operandy musí být typu Bool.");
			}
			expression->dataType = DATA_BOOL;
			break;
		default:
			error_exit(ERR_INTERNAL, expression->lineNum,
					   "Operátor zatím nepodporován.");
			break;
	}
	return expression->dataType;
}
static DataType semantic_check_unary_op(ASTNode* expression, SymTable* st) {
	DataType operand_type =
		semantic_check_expression(expression->unaryOp.operand, st);
	if (expression->unaryOp.op == OP_NOT) {
		if (operand_type != DATA_BOOL) {
			error_exit(ERR_TYPE, expression->lineNum,
					   "Operand musí být typu Bool.");
		}
		expression->dataType = DATA_BOOL;
		return expression->dataType;
	}
	if (!(expression->unaryOp.op == OP_UNARY_PLUS ||
		  expression->unaryOp.op == OP_UNARY_MINUS)) {
		error_exit(ERR_INTERNAL, expression->lineNum,
				   "Neznámý unární operátor při semantické analýze.");
	}
	if (!is_numeric(operand_type)) {
		error_exit(ERR_TYPE, expression->lineNum,
				   "Operand musí být číselného typu.");
	}
	expression->dataType = operand_type;
	return expression->dataType;
}
static bool is_assignable(DataType target, DataType source) {
	return target == source || (target == DATA_DOUBLE && source == DATA_INT);
}
static void semantic_check_assignment(ASTNode* assignment, SymTable* st) {
	DataType expr_type =
		semantic_check_expression(assignment->assignment.expression, st);
	SymVar* var = st_find_var(st, assignment->assignment.name);
	if (var == NULL) {
		error_exit(ERR_SEMANTIC_UNDEFINED, assignment->lineNum,
				   "Proměnná není definována.");
	}
	if (!var->is_mutable) {
		error_exit(ERR_READONLY, assignment->lineNum,
				   "Nelze přiřadit hodnotu do neměnné proměnné.");
	}
	if (!is_assignable(var->type, expr_type)) {
		error_exit(ERR_TYPE, assignment->lineNum,
				   "Typ přiřazované hodnoty neodpovídá typu proměnné.");
	}
	assignment->dataType = var->type;
}

static void semantic_check_scoped_block(ASTNode* block, SymTable* st) {
	if (!st_enter_scope(st)) {
		error_exit(ERR_INTERNAL, block->lineNum,
				   "Chyba při vstupu do nové oblasti symbolické tabulky.");
	}
	semantic_check_block(block, st);
	st_leave_scope(st);
}
static void semantic_check_if(ASTNode* if_statement, SymTable* st) {
	DataType condition_type =
		semantic_check_expression(if_statement->ifStatement.condition, st);
	if (condition_type != DATA_BOOL) {
		error_exit(ERR_TYPE, if_statement->lineNum,
				   "Podmínka v příkazu if musí být typu Bool.");
	}
	semantic_check_scoped_block(if_statement->ifStatement.thenBlock, st);
	if (if_statement->ifStatement.elseBlock != NULL) {
		semantic_check_scoped_block(if_statement->ifStatement.elseBlock, st);
	}
}

static void semantic_check_while(ASTNode* while_statement, SymTable* st) {
	DataType condition_type = semantic_check_expression(
		while_statement->whileStatement.condition, st);
	if (condition_type != DATA_BOOL) {
		error_exit(ERR_TYPE, while_statement->lineNum,
				   "Podmínka v příkazu while musí být typu Bool.");
	}
	semantic_check_scoped_block(while_statement->whileStatement.body, st);
}

static void semantic_check_return(ASTNode* return_statement, SymTable* st) {
	DataType return_type = current_function->function.returnType;
	if (return_statement->returnStatement.expression == NULL) {
		if (return_type != DATA_UNIT) {
			error_exit(ERR_TYPE, return_statement->lineNum,
					   "Funkce s návratovým typem musí vracet hodnotu.");
		}
	} else {
		DataType expr_type = semantic_check_expression(
			return_statement->returnStatement.expression, st);
		if (return_type == DATA_UNKNOWN) {
			error_exit(ERR_TYPE, return_statement->lineNum,
					   "Funkce obsahující return musí mít explicitně uvedený "
					   "návratový typ.");
		}
		if (return_type != DATA_UNIT &&
			!is_assignable(return_type, expr_type)) {
			error_exit(ERR_TYPE, return_statement->lineNum,
					   "Typ vracené hodnoty neodpovídá deklarovanému "
					   "návratovému typu funkce.");
		}
	}
}

static DataType semantic_check_function_call(ASTNode* call, SymTable* st) {
	SymFunc* func = st_find_func(st, call->functionCall.name);
	if (func == NULL) {
		error_exit(ERR_SEMANTIC_UNDEFINED, call->lineNum,
				   "Funkce není definována.");
	}
	if (func->param_count != call->functionCall.args.size) {
		error_exit(ERR_CALL, call->lineNum,
				   "Nesprávný počet argumentů při volání funkce.");
	}
	for (size_t i = 0; i < call->functionCall.args.size; i++) {
		DataType arg_type =
			semantic_check_expression(call->functionCall.args.items[i], st);
		if (func->param_types[i] != DATA_ANY &&
			!is_assignable(func->param_types[i], arg_type)) {
			error_exit(ERR_CALL, call->lineNum,
					   "Typ argumentu neodpovídá deklarovanému typu "
					   "parametru funkce.");
		}
	}
	if (!func->is_builtin) {
		size_t index = find_function_index(call->functionCall.name);
		if (function_state[index] == 1 && func->return_type == DATA_UNKNOWN) {
			error_exit(
				ERR_TYPE, call->lineNum,
				"Funkce je volána rekurzivně, ale návratový typ ještě nebyl "
				"určen.");
		}
		if (function_state[index] == 0) {
			ASTNode* saved_function = current_function;
			TStack save_scope = st->scopes;
			InitStack(&st->scopes);
			semantic_check_function_body(
				current_program->program.functions.items[index], st);
			st->scopes = save_scope;
			current_function = saved_function;
		}
	}

	call->dataType = func->return_type;
	return func->return_type;
}

static DataType block_result_type(ASTNode* block) {
	if (block->block.statements.size == 0) {
		return DATA_UNIT;
	}
	ASTNode* last =
		block->block.statements.items[block->block.statements.size - 1];
	switch (last->kind) {
		case NODE_EXPRESSION:
			return last->expressionStatement.expression->dataType;
		case NODE_ASSIGNMENT:
		case NODE_WHILE:
		case NODE_DECLARATION:
			return DATA_UNIT;
		default:
			return DATA_UNKNOWN;
	}
}
static bool block_ends_validly(ASTNode* block, DataType declared) {
	if (declared == DATA_UNIT) {
		return true;
	}
	if (block == NULL || block->block.statements.size == 0) {
		return declared == DATA_UNKNOWN;
	}
	ASTNode* last =
		block->block.statements.items[block->block.statements.size - 1];
	if (last->kind == NODE_RETURN) {
		return true;
	}
	if (last->kind == NODE_IF) {
		return block_ends_validly(last->ifStatement.thenBlock, declared) &&
			   block_ends_validly(last->ifStatement.elseBlock, declared);
	}

	return declared == DATA_UNKNOWN && block_result_type(block) == DATA_UNIT;
}
static void semantic_check_function_body(ASTNode* func, SymTable* st) {
	size_t index = find_function_index(func->function.name);
	function_state[index] = 1;
	if (st_enter_scope(st) == false) {
		error_exit(ERR_INTERNAL, func->lineNum,
				   "Chyba při vstupu do nové oblasti symbolické tabulky.");
	}
	for (size_t j = 0; j < func->function.paramCount; j++) {
		if (!st_add_var(st, func->function.params[j].name,
						func->function.params[j].type, false)) {
			error_exit(ERR_REDEFINITION, func->lineNum,
					   "Chyba při přidávání parametru do symbolické tabulky.");
		}
	}
	current_function = func;
	semantic_check_block(func->function.body, st);
	DataType result = block_result_type(func->function.body);
	DataType declared_return_type = func->function.returnType;
	if (declared_return_type != DATA_UNKNOWN &&
		declared_return_type != DATA_UNIT && result != DATA_UNKNOWN &&
		!is_assignable(declared_return_type, result)) {
		error_exit(ERR_TYPE, func->lineNum,
				   "Návratový typ funkce neodpovídá typu posledního výrazu "
				   "v těle funkce.");
	}
	Nodelist* statements = &func->function.body->block.statements;
	if (statements->size > 0 &&
		statements->items[statements->size - 1]->kind == NODE_IF &&
		!block_ends_validly(func->function.body, declared_return_type)) {
		error_exit(ERR_TYPE, func->lineNum,
				   "Tělo funkce končící příkazem if musí ve všech větvích "
				   "vracet hodnotu příkazem return.");
	}
	if (declared_return_type == DATA_UNKNOWN) {
		DataType inferred = result;
		if (inferred == DATA_UNKNOWN) {
			inferred = DATA_UNIT;
		}
		func->function.returnType = inferred;
		SymFunc* sym_func = st_find_func(st, func->function.name);
		sym_func->return_type = inferred;
	}
	if (func->function.isMain && func->function.returnType != DATA_UNIT) {
		error_exit(ERR_TYPE, func->lineNum,
				   "Funkce main musí mít návratový typ Unit.");
	}
	st_leave_scope(st);
	current_function = NULL;
	function_state[index] = 2;
}

static size_t find_function_index(const char* name) {
	for (size_t i = 0; i < current_program->program.functions.size; i++) {
		if (strcmp(current_program->program.functions.items[i]->function.name,
				   name) == 0) {
			return i;
		}
	}
	return current_program->program.functions.size;
}

void semantic_analyze(ASTNode* program, SymTable* st) {
	semantic_declare_functions(program, st);
	current_program = program;
	function_state = calloc(program->program.functions.size, sizeof(int));
	if (function_state == NULL) {
		error_exit(ERR_INTERNAL, 0, "Alokace paměti selhala.");
	}
	semantic_check_bodies(program, st);
	free(function_state);
	function_state = NULL;
	current_program = NULL;
}

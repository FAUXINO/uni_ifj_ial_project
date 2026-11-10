#include "semantic.h"
#include <stdlib.h>
#include "error.h"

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
static void semantic_check_bodies(ASTNode* program, SymTable* st) {}

void semantic_analyze(ASTNode* program, SymTable* st) {
	semantic_declare_functions(program, st);
	semantic_check_bodies(program, st);
}
/**
 * @file semantic.c
 * @brief Implementace sémantické analýzy
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Filip Hájek (xhajekf00)
 */

#include "semantic.h"

#include <stdlib.h>
#include <string.h>

#include "error.h"

static ASTNode *currentFunction = NULL; /**< Aktuální funkce, která se právě zpracovává */
static ASTNode *currentProgram = NULL; /**< Kořen AST, který reprezentuje celý program, platí jen po
                                          dobu semantic_analyze, pak je NULL */
static int *functionState = NULL; /**< Pole stavů funkcí: 0 = neprošly kontrolou, 1 = procházejí
                                             kontrolou, 2 = prošly kontrolou, index odpovídá pořadí
                                     funkcí v programu */
static void semantic_check_block(ASTNode *block, SymTable *st);
static void semantic_check_statement(ASTNode *statement, SymTable *st);
static DataType semantic_check_expression(ASTNode *expr, SymTable *st);
static bool is_numeric(DataType type);
static DataType arithmetic_result(DataType left, DataType right, int line);
static DataType semantic_check_identifier(ASTNode *expression, SymTable *st);
static DataType semantic_check_binary_op(ASTNode *expression, SymTable *st);
static DataType semantic_check_unary_op(ASTNode *expression, SymTable *st);
static bool is_assignable(DataType target, DataType source);
static void semantic_check_assignment(ASTNode *assignment, SymTable *st);
static void semantic_check_declaration(ASTNode *declaration, SymTable *st);
static void semantic_check_scoped_block(ASTNode *block, SymTable *st);
static void semantic_check_if(ASTNode *ifStatement, SymTable *st);
static void semantic_check_while(ASTNode *whileStatement, SymTable *st);
static void semantic_check_return(ASTNode *returnStatement, SymTable *st);
static DataType semantic_check_function_call(ASTNode *call, SymTable *st);
static DataType block_result_type(ASTNode *block);
static bool block_ends_validly(ASTNode *block, DataType declared);
static void semantic_check_function_body(ASTNode *func, SymTable *st);
static size_t find_function_index(const char *name);

/**
 * @brief První průchod AST, deklaruje všechny funkce do tabulky symbolů
 * @note Zkontroluje duplicitní funkce a že je právě jedna main bez parametrů s
 * typem Unit. První chyba ukončí program přes error_exit().
 * @param program Kořen AST, musí být platný ukazatel
 * @param st Tabulka symbolů, do které se funkce ukládají
 */
static void semantic_declare_functions(ASTNode *program, SymTable *st) {
    size_t mainCount = 0;
    for (size_t i = 0; i < program->program.functions.size; i++) {
        ASTNode *func = program->program.functions.items[i];
        SymFunc *symFunc = malloc(sizeof(SymFunc));
        if (symFunc == NULL) {
            error_exit(ERR_INTERNAL, func->lineNum, "Alokace paměti selhala při deklaraci funkce.");
        }
        symFunc->paramCount = func->function.paramCount;
        symFunc->returnType = func->function.returnType;
        symFunc->hasReturnType = func->function.returnType != DATA_UNKNOWN;
        symFunc->isBuiltin = false;

        if (func->function.paramCount > 0) {
            symFunc->paramTypes = malloc(func->function.paramCount * sizeof(DataType));
            if (symFunc->paramTypes == NULL) {
                error_exit(ERR_INTERNAL, 0, "Alokace paměti selhala při deklaraci funkce.");
            }
            for (size_t j = 0; j < func->function.paramCount; j++) {
                symFunc->paramTypes[j] = func->function.params[j].type;
            }
        } else {
            symFunc->paramTypes = NULL;
        }
        if (!st_add_func(st, func->function.name, symFunc)) {
            error_exit(ERR_REDEFINITION, func->lineNum,
                       "Chyba při přidávání funkce do symbolické tabulky.");
        }

        if (func->function.isMain) {
            mainCount++;
            if (mainCount > 1) {
                error_exit(ERR_REDEFINITION, func->lineNum, "Více než jedna funkce main.");
            }
            if (func->function.paramCount > 0) {
                error_exit(ERR_CALL, func->lineNum, "Funkce main nesmí mít parametry.");
            }
            if (symFunc->hasReturnType && func->function.returnType != DATA_UNIT) {
                error_exit(ERR_TYPE, func->lineNum, "Funkce main musí mít návratový typ Unit.");
            }
        }
    }
    if (mainCount == 0) {
        error_exit(ERR_SEMANTIC_UNDEFINED, 0, "Chybí definice funkce main.");
    }
}
/**
 * @brief Druhý průchod AST, kontroluje těla funkcí.
 * @note Kontroluje správnost použití proměnných a výrazů v tělech funkcí.
 * Funkce, které už byly zkontrolovány při odvozování návratového typu, se
 * přeskočí.
 * @param program Kořen AST, musí být platný ukazatel
 * @param st Tabulka symbolů pro hledání funkcí a proměnných, musí být platný
 * ukazatel
 */
static void semantic_check_bodies(ASTNode *program, SymTable *st) {
    for (size_t i = 0; i < program->program.functions.size; i++) {
        ASTNode *func = program->program.functions.items[i];
        if (functionState[i] == 2) {
            continue;
        }
        semantic_check_function_body(func, st);
    }
}

/**
 * @brief Kontroluje tělo bloku.
 * @note Blok sám neotvírá novou oblast tabulky symbolů, to dělá
 * semantic_check_scoped_block.
 * @param block Blok, musí být platný ukazatel
 * @param st Tabulka symbolů pro hledání proměnných, musí být platný ukazatel
 */
static void semantic_check_block(ASTNode *block, SymTable *st) {
    for (size_t i = 0; i < block->block.statements.size; i++) {
        ASTNode *statement = block->block.statements.items[i];
        semantic_check_statement(statement, st);
    }
}

/**
 * @brief Kontroluje jeden příkaz podle jeho typu a volá příslušnou funkci pro
 * kontrolu.
 * @note Pokud je druh uzlu neznámý, ukončí program přes
 * error_exit(ERR_INTERNAL).
 * @param statement Příkaz, musí být platný ukazatel
 * @param st Tabulka symbolů pro hledání proměnných, musí být platný ukazatel
 */
static void semantic_check_statement(ASTNode *statement, SymTable *st) {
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
        semantic_check_expression(statement->expressionStatement.expression, st);
        break;
    default:
        error_exit(ERR_INTERNAL, statement->lineNum, "Neznámý typ uzlu při semantické analýze.");
    }
}

/**
 * @brief Kontroluje výraz a zjistí jeho typ.
 * @note Neznámý druh uzlu je interní chyba a ukončí program přes
 * error_exit(ERR_INTERNAL).
 * @param expression Výraz, musí být platný ukazatel
 * @param st Tabulka symbolů pro hledání proměnných a funkcí, musí být platný
 * ukazatel
 * @return Typ výsledku výrazu, který se uloží do uzlu AST, aby ho generátor
 * nemusel počítat znovu. U literálů se typ jen čte, nezapisuje se.
 */
static DataType semantic_check_expression(ASTNode *expression, SymTable *st) {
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
        error_exit(ERR_INTERNAL, expression->lineNum, "Neznámý typ uzlu při semantické analýze.");
    }
    return DATA_UNKNOWN;
}

/**
 * @brief Kontroluje, zda je typ číselný.
 * @param type Kontrolovaný typ, musí být platný
 * @return true, pokud je typ číselný, jinak false
 */
static bool is_numeric(DataType type) { return type == DATA_INT || type == DATA_DOUBLE; }

/**
 * @brief Určí typ výsledku aritmetické operace. Oba Int dá Int, jakmile je
 * aspoň jeden Double, výsledek je Double.
 * @note Pokud některý operand není číselný, ukončí program přes
 * error_exit(ERR_TYPE).
 * @param left Levý operand
 * @param right Pravý operand
 * @param line Číslo řádku, kde se operace nachází
 * @return Typ výsledku operace
 */
static DataType arithmetic_result(DataType left, DataType right, int line) {
    if (!is_numeric(left) || !is_numeric(right)) {
        error_exit(ERR_TYPE, line, "Operandy musí být číselného typu.");
    }
    if (left == DATA_DOUBLE || right == DATA_DOUBLE) {
        return DATA_DOUBLE;
    }
    return DATA_INT;
}

/**
 * @brief Kontroluje deklaraci proměnné a její inicializaci, pokud je typ
 * uvedený, platí ten, pokud není, vezme se z inicializačního výrazu.
 * @note Chyby: neurčitelný typ inicializace nebo typ, který nesedí s uvedeným,
 * ukončí program přes error_exit(ERR_TYPE). Proměnná, která už v aktuální
 * oblasti existuje, ukončí program přes error_exit(ERR_REDEFINITION).
 * @note Výsledný typ se uloží do uzlu deklarace.
 * @param declaration Deklarace, musí být platný ukazatel
 * @param st Tabulka symbolů pro přidání proměnné, musí být platný ukazatel
 */
static void semantic_check_declaration(ASTNode *declaration, SymTable *st) {
    DataType varType = semantic_check_expression(declaration->declaration.initExpression, st);
    if (varType == DATA_UNKNOWN) {
        error_exit(ERR_TYPE, declaration->lineNum, "Nelze určit typ inicializačního výrazu.");
    }
    DataType declaredType = declaration->declaration.declaredType;
    if (declaredType != DATA_UNKNOWN) {
        if (!is_assignable(declaredType, varType)) {
            error_exit(ERR_TYPE, declaration->lineNum,
                       "Typ inicializačního výrazu neodpovídá deklarovanému typu.");
        }
        varType = declaredType;
    }
    if (!(st_add_var(st, declaration->declaration.name, varType, declaration->declaration.isVar))) {
        error_exit(ERR_REDEFINITION, declaration->lineNum,
                   "Nelze přidat proměnnou do tabulky symbolů.");
    }
    declaration->dataType = varType;
}

/**
 * @brief Kontroluje identifikátor, najde jeho proměnnou a typ.
 * @note Když proměnná není definovaná, ukončí program přes
 * error_exit(ERR_SEMANTIC_UNDEFINED). Zjištěný typ se uloží do uzlu AST.
 * @param expression Výraz s identifikátorem, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 * @return Typ identifikátoru
 */
static DataType semantic_check_identifier(ASTNode *expression, SymTable *st) {
    SymVar *var = st_find_var(st, expression->identifier.name);
    if (var == NULL) {
        error_exit(ERR_SEMANTIC_UNDEFINED, expression->lineNum, "Proměnná není definována.");
    } else {
        expression->dataType = var->type;
    }
    return expression->dataType;
}

/**
 * @brief Kontroluje binární operaci.
 * @note +, -, *, / nad čísly (arithmetic_result), + navíc nad dvěma řetězci
 * dává String
 * @note <, <=, >, >= nad čísly nebo dvěma řetězci dává Bool
 * @note ==, != nad dvěma stejnými typy nebo nad čísly dává Bool
 * @note &&, || nad dvěma Bool dává Bool
 * @note Pokud operandy nesedí, ukončí program přes error_exit(ERR_TYPE).
 * Neznámý operátor je interní chyba (ERR_INTERNAL).
 * @param expression Výraz s binární operací, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 * @return Typ výsledku operace
 */
static DataType semantic_check_binary_op(ASTNode *expression, SymTable *st) {
    DataType leftType = semantic_check_expression(expression->binaryOp.left, st);
    DataType rightType = semantic_check_expression(expression->binaryOp.right, st);

    switch (expression->binaryOp.op) {
    case OP_ADD:
        if (leftType == DATA_STRING && rightType == DATA_STRING) {
            expression->dataType = DATA_STRING;
        } else {
            expression->dataType = arithmetic_result(leftType, rightType, expression->lineNum);
        }
        break;
    case OP_SUB:
    case OP_MUL:
    case OP_DIV:
        expression->dataType = arithmetic_result(leftType, rightType, expression->lineNum);
        break;
    case OP_LSSR:
    case OP_LSSREQL:
    case OP_GRTR:
    case OP_GRTREQL:
        if (!((is_numeric(leftType) && is_numeric(rightType)) ||
              (leftType == DATA_STRING && rightType == DATA_STRING))) {
            error_exit(ERR_TYPE, expression->lineNum,
                       "Operandy musí být číselného typu nebo oba "
                       "stringy.");
        }
        expression->dataType = DATA_BOOL;
        break;
    case OP_EQL:
    case OP_NEQL:
        if (!(leftType == rightType || (is_numeric(leftType) && is_numeric(rightType)))) {
            error_exit(ERR_TYPE, expression->lineNum, "Operandy musí být stejného typu.");
        }
        expression->dataType = DATA_BOOL;
        break;
    case OP_AND:
    case OP_OR:
        if (leftType != DATA_BOOL || rightType != DATA_BOOL) {
            error_exit(ERR_TYPE, expression->lineNum, "Operandy musí být typu Bool.");
        }
        expression->dataType = DATA_BOOL;
        break;
    default:
        error_exit(ERR_INTERNAL, expression->lineNum, "Operátor zatím nepodporován.");
        break;
    }
    return expression->dataType;
}

/**
 * @brief Kontroluje unární operaci, ! vyžaduje Bool a dává Bool, + a - vyžadují
 * číslo a výsledek má stejný typ jako operand.
 * @note Špatný operand ukončí program přes error_exit(ERR_TYPE), neznámý
 * operátor je interní chyba (ERR_INTERNAL).
 * @param expression Výraz s unární operací, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 * @return Typ výsledku operace
 */
static DataType semantic_check_unary_op(ASTNode *expression, SymTable *st) {
    DataType operandType = semantic_check_expression(expression->unaryOp.operand, st);
    if (expression->unaryOp.op == OP_NOT) {
        if (operandType != DATA_BOOL) {
            error_exit(ERR_TYPE, expression->lineNum, "Operand musí být typu Bool.");
        }
        expression->dataType = DATA_BOOL;
        return expression->dataType;
    }
    if (!(expression->unaryOp.op == OP_UNARY_PLUS || expression->unaryOp.op == OP_UNARY_MINUS)) {
        error_exit(ERR_INTERNAL, expression->lineNum,
                   "Neznámý unární operátor při semantické analýze.");
    }
    if (!is_numeric(operandType)) {
        error_exit(ERR_TYPE, expression->lineNum, "Operand musí být číselného typu.");
    }
    expression->dataType = operandType;
    return expression->dataType;
}

/**
 * @brief Kontroluje, zda je typ přiřazovatelný, hodnotu lze přiřadit, pokud
 * jsou oba typy stejné nebo když se Int přiřadí do Double. Opačně to není
 * přiřaditelné.
 * @param target Cílový typ
 * @param source Typ přiřazované hodnoty
 * @return true, pokud je přiřazovatelný, jinak false
 */
static bool is_assignable(DataType target, DataType source) {
    return target == source || (target == DATA_DOUBLE && source == DATA_INT);
}

/**
 * @brief Kontroluje přiřazení.
 * @note Nedefinovaná proměnná ukončí program přes
 * error_exit(ERR_SEMANTIC_UNDEFINED).
 * @note Přiřazení do val nebo do parametru funkce ukončí program přes
 * error_exit(ERR_READONLY).
 * @note Nesedí typ hodnoty s typem proměnné: error_exit(ERR_TYPE).
 * @param assignment Přiřazení, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 */
static void semantic_check_assignment(ASTNode *assignment, SymTable *st) {
    DataType exprType = semantic_check_expression(assignment->assignment.expression, st);
    SymVar *var = st_find_var(st, assignment->assignment.name);
    if (var == NULL) {
        error_exit(ERR_SEMANTIC_UNDEFINED, assignment->lineNum, "Proměnná není definována.");
    }
    if (!var->isMutable) {
        error_exit(ERR_READONLY, assignment->lineNum,
                   "Nelze přiřadit hodnotu do neměnné proměnné.");
    }
    if (!is_assignable(var->type, exprType)) {
        error_exit(ERR_TYPE, assignment->lineNum,
                   "Typ přiřazované hodnoty neodpovídá typu proměnné.");
    }
    assignment->dataType = var->type;
}

/**
 * @brief Kontroluje blok s oblastí platnosti, otevře novou oblast, zkontroluje
 * obsah a uzavře oblast. Používá se pro bloky if, else a while.
 * @note Pokud se nepodaří otevřít novou oblast, ukončí program přes
 * error_exit(ERR_INTERNAL).
 * @param block Blok, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 */
static void semantic_check_scoped_block(ASTNode *block, SymTable *st) {
    if (!st_enter_scope(st)) {
        error_exit(ERR_INTERNAL, block->lineNum,
                   "Chyba při vstupu do nové oblasti symbolické tabulky.");
    }
    semantic_check_block(block, st);
    st_leave_scope(st);
}
/**
 * @brief Kontroluje příkaz if.
 * @note Podmínka musí být typu Bool, jinak ukončí program přes
 * error_exit(ERR_TYPE). Tělo if a else se kontroluje v
 * semantic_check_scoped_block.
 * @note Větev else je volitelná, elseBlock může být NULL.
 * @param ifStatement Příkaz if, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 */
static void semantic_check_if(ASTNode *ifStatement, SymTable *st) {
    DataType conditionType = semantic_check_expression(ifStatement->ifStatement.condition, st);
    if (conditionType != DATA_BOOL) {
        error_exit(ERR_TYPE, ifStatement->lineNum, "Podmínka v příkazu if musí být typu Bool.");
    }
    semantic_check_scoped_block(ifStatement->ifStatement.thenBlock, st);
    if (ifStatement->ifStatement.elseBlock != NULL) {
        semantic_check_scoped_block(ifStatement->ifStatement.elseBlock, st);
    }
}

/**
 * @brief Kontroluje příkaz while.
 * @note Podmínka musí být typu Bool, jinak ukončí program přes
 * error_exit(ERR_TYPE). Tělo while se kontroluje v semantic_check_scoped_block.
 * @param whileStatement Příkaz while, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 */
static void semantic_check_while(ASTNode *whileStatement, SymTable *st) {
    DataType conditionType =
        semantic_check_expression(whileStatement->whileStatement.condition, st);
    if (conditionType != DATA_BOOL) {
        error_exit(ERR_TYPE, whileStatement->lineNum,
                   "Podmínka v příkazu while musí být typu Bool.");
    }
    semantic_check_scoped_block(whileStatement->whileStatement.body, st);
}

/**
 * @brief Kontroluje příkaz return.
 * @note return bez výrazu je povolený jen ve funkci s návratovým typem Unit.
 * @note return s výrazem vyžaduje, aby funkce měla návratový typ explicitně
 * uvedený. Typ výrazu musí jít přiřadit do návratového typu.
 * @note Porušení těchto pravidel ukončí program přes error_exit(ERR_TYPE).
 * @note Ověří, že return odpovídá návratovému typu funkce currentFunction.
 * @param returnStatement Příkaz return, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 */
static void semantic_check_return(ASTNode *returnStatement, SymTable *st) {
    DataType returnType = currentFunction->function.returnType;
    if (returnStatement->returnStatement.expression == NULL) {
        if (returnType != DATA_UNIT) {
            error_exit(ERR_TYPE, returnStatement->lineNum,
                       "Funkce s návratovým typem musí vracet hodnotu.");
        }
    } else {
        DataType exprType =
            semantic_check_expression(returnStatement->returnStatement.expression, st);
        if (returnType == DATA_UNKNOWN) {
            error_exit(ERR_TYPE, returnStatement->lineNum,
                       "Funkce obsahující return musí mít explicitně uvedený "
                       "návratový typ.");
        }
        if (returnType != DATA_UNIT && !is_assignable(returnType, exprType)) {
            error_exit(ERR_TYPE, returnStatement->lineNum,
                       "Typ vracené hodnoty neodpovídá deklarovanému "
                       "návratovému typu funkce.");
        }
    }
}
/**
 * @brief Kontroluje volání funkce, zjišťuje typy argumentů a návratového typu.
 * @note Pokud je volaná funkce nedefinovaná, ukončí program přes
 * error_exit(ERR_SEMANTIC_UNDEFINED). Pokud je špatný počet argumentů, ukončí
 * program přes error_exit(ERR_CALL).
 * @note Špatný typ argumentu u běžného volání ukončí program přes
 * error_exit(ERR_CALL), u volání člena (x.length) přes error_exit(ERR_TYPE).
 * @note Pokud je volaná funkce rekurzivní a návratový typ ještě nebyl určen,
 * ukončí program přes error_exit(ERR_TYPE).
 * @note Pokud volaná funkce ještě nebyla zkontrolována, zkontroluje se její
 * tělo hned, aby se odvodil návratový typ. Při tom se uloží currentFunction a
 * zásobník oblastí a po návratu se obnoví, aby se neovlivnilo volání z jiných
 * funkcí.
 * @param call Volání funkce, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 * @return Návratový typ funkce
 */
static DataType semantic_check_function_call(ASTNode *call, SymTable *st) {
    SymFunc *func = st_find_func(st, call->functionCall.name);
    if (func == NULL) {
        error_exit(ERR_SEMANTIC_UNDEFINED, call->lineNum, "Funkce není definována.");
    }
    if (func->paramCount != call->functionCall.args.size) {
        error_exit(ERR_CALL, call->lineNum, "Nesprávný počet argumentů při volání funkce.");
    }
    for (size_t i = 0; i < call->functionCall.args.size; i++) {
        DataType argType = semantic_check_expression(call->functionCall.args.items[i], st);
        if (func->paramTypes[i] != DATA_ANY && !is_assignable(func->paramTypes[i], argType)) {
            if (call->functionCall.isMember) {
                error_exit(ERR_TYPE, call->lineNum,
                           "Typ argumentu neodpovídá deklarovanému typu "
                           "parametru metody.");
            }
            error_exit(ERR_CALL, call->lineNum,
                       "Typ argumentu neodpovídá deklarovanému typu "
                       "parametru funkce.");
        }
    }
    if (!func->isBuiltin) {
        size_t index = find_function_index(call->functionCall.name);
        if (functionState[index] == 1 && func->returnType == DATA_UNKNOWN) {
            error_exit(ERR_TYPE, call->lineNum,
                       "Funkce je volána rekurzivně, ale návratový typ ještě nebyl "
                       "určen.");
        }
        if (functionState[index] == 0) {
            ASTNode *savedFunction = currentFunction;
            TStack saveScope = st->scopes;
            init_stack(&st->scopes);
            semantic_check_function_body(currentProgram->program.functions.items[index], st);
            st->scopes = saveScope;
            currentFunction = savedFunction;
        }
    }

    call->dataType = func->returnType;
    return func->returnType;
}

/**
 * @brief Vrátí typ výsledku bloku.
 * @note Výsledek bloku je typ jeho posledního příkazu. U výrazu je to jeho typ,
 * u přiřazení, while a deklarace je to Unit, prázdný blok je také Unit, u
 * ostatních příkazů (například if a return) typ není znám.
 * @note Funkce čte typy, které jsou uložené v uzlech, takže se smí volat až
 * poté, co se blok zkontroloval.
 * @param block Blok, musí být platný ukazatel
 * @return Typ posledního příkazu, nebo DATA_UNKNOWN, pokud ho nelze určit
 */
static DataType block_result_type(ASTNode *block) {
    if (block->block.statements.size == 0) {
        return DATA_UNIT;
    }
    ASTNode *last = block->block.statements.items[block->block.statements.size - 1];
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
/**
 * @brief Kontroluje, zda tělo končí tak, jak to dovoluje návratový typ funkce.
 * @note Pokud je declared Unit, platí cokoliv.
 * @note Prázdný nebo NULL blok je platný jen tehdy, když typ není uvedený
 * (DATA_UNKNOWN).
 * @note Blok končící return je platný.
 * @note Blok končící if se kontroluje rekurzivně v obou větvích.
 * @note Jinak je platný jen tehdy, když typ není uvedený a výsledek bloku je
 * Unit.
 * @param block Blok, může být NULL
 * @param declared Návratový typ funkce, DATA_UNKNOWN, pokud není uvedený
 * @return true, pokud blok končí platně, jinak false
 */
static bool block_ends_validly(ASTNode *block, DataType declared) {
    if (declared == DATA_UNIT) {
        return true;
    }
    if (block == NULL || block->block.statements.size == 0) {
        return declared == DATA_UNKNOWN;
    }
    ASTNode *last = block->block.statements.items[block->block.statements.size - 1];
    if (last->kind == NODE_RETURN) {
        return true;
    }
    if (last->kind == NODE_IF) {
        return block_ends_validly(last->ifStatement.thenBlock, declared) &&
               block_ends_validly(last->ifStatement.elseBlock, declared);
    }

    return declared == DATA_UNKNOWN && block_result_type(block) == DATA_UNIT;
}
/**
 * @brief Kontroluje tělo funkce a odvozuje její návratový typ, pokud není
 * uveden.
 * @note Postup : otevře oblast, přidá parametry jako neměnné proměnné,
 * zkontroluje tělo, oblast zavře.
 * @note Kontroly : duplicitní jméno parametru error_exit(ERR_REDEFINITION), typ
 * posledního výrazu nesedí s uvedeným návratovým typem error_exit(ERR_TYPE),
 * tělo končící if nevrací ve všech větvích error_exit(ERR_TYPE), main nemá
 * návratový typ Unit error_exit(ERR_TYPE).
 * @note Odvození : pokud návratový typ není uvedený, odvodí se z výsledku těla
 * (neznámý výsledek je Unit) a zapíše se do AST i do tabulky symbolů.
 * @note Stav : na začátku se funkce označí jako „kontroluje se“ (1), na konci
 * jako „zkontrolovaná“ (2). Podle toho se pozná rekurze.
 * @param func Funkce, jejíž tělo se kontroluje, musí být platný ukazatel
 * @param st Tabulka symbolů, musí být platný ukazatel
 */
static void semantic_check_function_body(ASTNode *func, SymTable *st) {
    size_t index = find_function_index(func->function.name);
    functionState[index] = 1;
    if (st_enter_scope(st) == false) {
        error_exit(ERR_INTERNAL, func->lineNum,
                   "Chyba při vstupu do nové oblasti symbolické tabulky.");
    }
    for (size_t j = 0; j < func->function.paramCount; j++) {
        if (!st_add_var(st, func->function.params[j].name, func->function.params[j].type, false)) {
            error_exit(ERR_REDEFINITION, func->lineNum,
                       "Chyba při přidávání parametru do symbolické tabulky.");
        }
    }
    currentFunction = func;
    semantic_check_block(func->function.body, st);
    DataType result = block_result_type(func->function.body);
    DataType declaredReturnType = func->function.returnType;
    if (declaredReturnType != DATA_UNKNOWN && declaredReturnType != DATA_UNIT &&
        result != DATA_UNKNOWN && !is_assignable(declaredReturnType, result)) {
        error_exit(ERR_TYPE, func->lineNum,
                   "Návratový typ funkce neodpovídá typu posledního výrazu "
                   "v těle funkce.");
    }
    Nodelist *statements = &func->function.body->block.statements;
    if (statements->size > 0 && statements->items[statements->size - 1]->kind == NODE_IF &&
        !block_ends_validly(func->function.body, declaredReturnType)) {
        error_exit(ERR_TYPE, func->lineNum,
                   "Tělo funkce končící příkazem if musí ve všech větvích "
                   "vracet hodnotu příkazem return.");
    }
    if (declaredReturnType == DATA_UNKNOWN) {
        DataType inferred = result;
        if (inferred == DATA_UNKNOWN) {
            inferred = DATA_UNIT;
        }
        func->function.returnType = inferred;
        SymFunc *symFunc = st_find_func(st, func->function.name);
        symFunc->returnType = inferred;
    }
    if (func->function.isMain && func->function.returnType != DATA_UNIT) {
        error_exit(ERR_TYPE, func->lineNum, "Funkce main musí mít návratový typ Unit.");
    }
    st_leave_scope(st);
    currentFunction = NULL;
    functionState[index] = 2;
}
/**
 * @brief Najde index funkce v seznamu funkcí.
 * @param name Jméno funkce, musí být platný ukazatel
 * @return Index funkce v seznamu funkcí, nebo velikost seznamu, pokud není
 * nalezena
 */
static size_t find_function_index(const char *name) {
    for (size_t i = 0; i < currentProgram->program.functions.size; i++) {
        if (strcmp(currentProgram->program.functions.items[i]->function.name, name) == 0) {
            return i;
        }
    }
    return currentProgram->program.functions.size;
}

void semantic_analyze(ASTNode *program, SymTable *st) {
    semantic_declare_functions(program, st);
    currentProgram = program;
    functionState = calloc(program->program.functions.size, sizeof(int));
    if (functionState == NULL) {
        error_exit(ERR_INTERNAL, 0, "Alokace paměti selhala.");
    }
    semantic_check_bodies(program, st);
    free(functionState);
    functionState = NULL;
    currentProgram = NULL;
}

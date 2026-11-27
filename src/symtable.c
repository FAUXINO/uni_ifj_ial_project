/**
 * @file symtable.c
 * @brief Implementace tabulky symbolů: proměnné, funkce a rozsahy platnosti.
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Filip Hájek (xhajekf00)
 */
#include "symtable.h"

#include <stdlib.h>

static bool st_add_builtin(SymTable *st, const char *name, DataType returnType, size_t paramCount,
                           const DataType *params);
static bool st_add_builtins(SymTable *st);

bool st_init(SymTable *st) {
    st->functions = ht_create(7);
    if (st->functions == NULL) {
        return false;
    }
    init_stack(&st->scopes);
    if (!st_add_builtins(st)) {
        st_destroy(st);
        return false;
    }
    return true;
}

bool st_enter_scope(SymTable *st) {
    HashTable *table = ht_create(7);
    if (table == NULL) {
        return false;
    }
    TData data;
    data.ptr = table;
    push(&st->scopes, data);
    return true;
}

void st_leave_scope(SymTable *st) {
    if (!is_empty(&st->scopes)) {
        HashTable *table = top(&st->scopes).ptr;
        ht_foreach(table, free);
        ht_destroy(table);
        pop(&st->scopes);
    }
}

bool st_add_var(SymTable *st, const char *name, DataType type, bool isMutable) {
    if (is_empty(&st->scopes)) {
        return false;
    }
    HashTable *table = top(&st->scopes).ptr;
    if (ht_contains(table, name)) {
        return false;
    }
    SymVar *var = malloc(sizeof(SymVar));
    if (var == NULL) {
        return false;
    }
    var->type = type;
    var->isMutable = isMutable;
    if (!ht_insert(table, name, var)) {
        free(var);
        return false;
    }
    return true;
}

SymVar *st_find_var(SymTable *st, const char *name) {
    TSElem *current = st->scopes.top;
    while (current != NULL) {
        HashTable *table = current->data.ptr;
        SymVar *var = ht_get(table, name);
        if (var != NULL) {
            return var;
        }
        current = current->next;
    }
    return NULL;
}

bool st_add_func(SymTable *st, const char *name, SymFunc *func) {
    if (ht_contains(st->functions, name)) {
        return false;
    }
    return ht_insert(st->functions, name, func);
}

SymFunc *st_find_func(SymTable *st, const char *name) { return ht_get(st->functions, name); }

/**
 * @brief Uvolní paměť použitou pro funkci v tabulce symbolů.
 * @note Funkce je callback pro ht_foreach, který st_destroy volá pro každou
 * funkci v tabulce symbolů.
 * @param data Ukazatel na funkci
 */
static void free_symfunc(void *data) {
    SymFunc *func = (SymFunc *)data;
    free(func->paramTypes);
    free(func);
}
void st_destroy(SymTable *st) {
    if (st->functions == NULL) {
        return;
    }
    ht_foreach(st->functions, free_symfunc);
    ht_destroy(st->functions);
    while (!is_empty(&st->scopes)) {
        st_leave_scope(st);
    }
    st->functions = NULL;
    st->scopes.top = NULL;
}

/**
 * @brief Přidá vestavěnou funkci do tabulky symbolů.
 * @note Funkce vytvoří vlastní kopii pole params, volající si proto může své
 * pole nechat na zásobníku.
 * @note paramCount může být 0, v takovém případě se paramTypes nastaví na NULL
 * a params smí být NULL.
 * @param st Ukazatel na tabulku symbolů
 * @param name Název funkce
 * @param returnType Návratový typ funkce
 * @param paramCount Počet parametrů funkce
 * @param params Pole typů parametrů
 * @return true, pokud byla operace úspěšná, jinak false, pokud selhala alokace
 * paměti nebo pokud funkce s daným názvem již existuje v tabulce symbolů
 */
static bool st_add_builtin(SymTable *st, const char *name, DataType returnType, size_t paramCount,
                           const DataType *params) {
    SymFunc *func = malloc(sizeof(SymFunc));
    if (func == NULL) {
        return false;
    }
    if (paramCount > 0) {
        func->paramTypes = malloc(paramCount * sizeof(DataType));
        if (func->paramTypes == NULL) {
            free(func);
            return false;
        } else {
            for (size_t i = 0; i < paramCount; i++) {
                func->paramTypes[i] = params[i];
            }
        }
    }
    if (paramCount == 0) {
        func->paramTypes = NULL;
    }
    func->paramCount = paramCount;
    func->returnType = returnType;
    func->hasReturnType = true;
    func->isBuiltin = true;
    if (!st_add_func(st, name, func)) {
        free(func->paramTypes);
        free(func);
        return false;
    }
    return true;
}

/**
 * @brief Přidá všechny vestavěné funkce do tabulky symbolů.
 * @note Parametr typu DATA_ANY znamená, že funkce může přijmout libovolný typ
 * argumentu.
 * @note $floor je název funkce pro člen .floor (rozšíření VALMEM), znak $ nelze
 * v IFJ26 napsat, takže se jméno nesrazí s funkcí uživatele.
 * @note readBoolean je vestavěná funkce navíc, která patří k rozšíření
 * BOOLTHEN.
 * @param st Ukazatel na tabulku symbolů
 * @return true, pokud byla operace úspěšná, jinak false, pokud selhala alokace
 * paměti
 */
static bool st_add_builtins(SymTable *st) {
    DataType printParams[] = {DATA_ANY};
    if (!st_add_builtin(st, "print", DATA_UNIT, 1, printParams)) {
        return false;
    }
    DataType strLengthParams[] = {DATA_STRING};
    if (!st_add_builtin(st, "strLength", DATA_INT, 1, strLengthParams)) {
        return false;
    }
    DataType subStrParams[] = {DATA_STRING, DATA_INT, DATA_INT};
    if (!st_add_builtin(st, "subStr", DATA_STRING, 3, subStrParams)) {
        return false;
    }
    DataType ordParams[] = {DATA_STRING, DATA_INT};
    if (!st_add_builtin(st, "ord", DATA_INT, 2, ordParams)) {
        return false;
    }
    DataType chrParams[] = {DATA_INT};
    if (!st_add_builtin(st, "chr", DATA_STRING, 1, chrParams)) {
        return false;
    }
    DataType toIntParams[] = {DATA_DOUBLE};
    if (!st_add_builtin(st, "toInt", DATA_INT, 1, toIntParams)) {
        return false;
    }
    DataType floorParams[] = {DATA_DOUBLE};
    if (!st_add_builtin(st, "$floor", DATA_DOUBLE, 1, floorParams)) {
        return false;
    }
    DataType toStrParams[] = {DATA_ANY};
    if (!st_add_builtin(st, "toStr", DATA_STRING, 1, toStrParams)) {
        return false;
    }
    if (!st_add_builtin(st, "readDouble", DATA_DOUBLE, 0, NULL)) {
        return false;
    }
    if (!st_add_builtin(st, "readLine", DATA_STRING, 0, NULL)) {
        return false;
    }
    if (!st_add_builtin(st, "readInt", DATA_INT, 0, NULL)) {
        return false;
    }
    if (!st_add_builtin(st, "readBoolean", DATA_BOOL, 0, NULL)) {
        return false;
    }
    return true;
}

/**
 * @file symtable.h
 * @brief Tabulka symbolů: proměnné a funkce, rozsahy platnosti.
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Filip Hájek (xhajekf00)
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

#include "hashtable.h"
#include "types.h"
#include "zasobnik.h"
/**
 * @brief Struktura pro reprezentaci proměnné v tabulce symbolů.
 */
typedef struct {
    DataType type;  /**< Typ proměnné */
    bool isMutable; /**< Určuje, zda je proměnná true pro var nebo false pro val
                     */
} SymVar;

/**
 * @brief Struktura pro reprezentaci funkce v tabulce symbolů.
 */
typedef struct {
    size_t paramCount;    /**< Počet parametrů funkce */
    DataType returnType;  /**< DATA_UNKNOWN, dokud se typ funkce bez zapsaného
                                                     typu neodvodí, a pak obsahuje odvozený typ */
    DataType *paramTypes; /**< Pole typů parametrů, pro funkci bez parametrů je
                                                     NULL */
    bool hasReturnType;   /**< true, pokud byl návratový typ zapsán explicitně */
    bool isBuiltin;       /**< Určuje, zda je funkce vestavěná */
} SymFunc;

/**
 * @brief Struktura pro reprezentaci tabulky symbolů.
 */
typedef struct {
    HashTable *functions; /**< HashTable pro ukládání všech funkcí */
    TStack scopes;        /**< Zásobník pro ukládání rozsahů platnosti proměnných,
                                             každá položka zásobníku je jedna tabulka proměnných pro
                                             jeden blok a hledání jde odshora dolů */
} SymTable;

/**
 * @brief Vytvoří prázdnou tabulku funkcí a prázdný zásobník rozsahů a do
 * tabulky funkcí vloží vestavěné funkce.
 *
 * @param st Ukazatel na tabulku symbolů
 * @return true, pokud byla inicializace úspěšná, jinak false, pokud selhala
 * alokace paměti
 */
bool st_init(SymTable *st);

/**
 * @brief Uvolní paměť použitou pro tabulku symbolů.
 * @note Uvolní všechny tabulky proměnných v zásobníku rozsahů a tabulku funkcí,
 * ale neuvolňuje samotnou strukturu tabulky symbolů.
 * @param st Ukazatel na tabulku symbolů
 */
void st_destroy(SymTable *st);

/**
 * @brief Vytvoří novou tabulku proměnných a vloží ji na vrchol zásobníku
 * rozsahů.
 * @param st Ukazatel na tabulku symbolů
 * @return true, pokud byla operace úspěšná, jinak false, pokud selhala alokace
 * paměti
 */
bool st_enter_scope(SymTable *st);

/**
 * @brief Odstraní tabulku proměnných z vrcholu zásobníku rozsahů.
 * @note Uvolní tabulku proměnných i záznamy v ní, proměnné z opuštěného bloku
 * už nejsou dostupné.
 * @param st Ukazatel na tabulku symbolů
 */
void st_leave_scope(SymTable *st);

/**
 * @brief Přidá proměnnou do tabulky symbolů.
 * @note Vkládá se vždy jen do tabulky proměnných na vrcholu zásobníku rozsahů,
 * kontrola redefinice se dívá jen do ní, proto je zastínění povolené.
 * @param st Ukazatel na tabulku symbolů
 * @param name Název proměnné
 * @param type Typ proměnné
 * @param isMutable Určuje, zda je proměnná true pro var a false pro val
 * @return true, pokud byla operace úspěšná, jinak false, pokud selhala alokace
 * paměti nebo pokud proměnná s daným názvem již existuje v aktuálním rozsahu
 */
bool st_add_var(SymTable *st, const char *name, DataType type, bool isMutable);

/**
 * @brief Najde proměnnou v tabulce symbolů.
 * @note Prochází zásobník rozsahů od vrcholu dolů a vrátí první nalezenou
 * proměnnou.
 * @note Vrácený ukazatel patří tabulce symbolů a volající ho neuvolňuje a nesmí
 * ho používat po st_leave_scope, protože se záznam uvolní.
 * @param st Ukazatel na tabulku symbolů
 * @param name Název proměnné
 * @return Ukazatel na proměnnou, pokud byla nalezena, jinak NULL
 */
SymVar *st_find_var(SymTable *st, const char *name);

/**
 * @brief Přidá funkci do tabulky symbolů.
 * @note Funkce func je při neúspěšném vložení uvolněna volajícím, při úspěšném
 * vložení je vlastnictví předáno tabulce symbolů a volající ji nesmí uvolňovat.
 * @param st Ukazatel na tabulku symbolů
 * @param name Název funkce
 * @param func Ukazatel na funkci
 * @return true, pokud byla operace úspěšná, jinak false, pokud selhala alokace
 * paměti nebo pokud funkce s daným názvem již existuje
 */
bool st_add_func(SymTable *st, const char *name, SymFunc *func);

/**
 * @brief Najde funkci v tabulce symbolů.
 * @param st Ukazatel na tabulku symbolů
 * @param name Název funkce
 * @return Ukazatel na funkci, pokud byla nalezena, jinak NULL
 */
SymFunc *st_find_func(SymTable *st, const char *name);

#endif

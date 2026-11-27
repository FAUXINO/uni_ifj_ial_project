/**
 * @file hashtable.h
 * @brief Hashovací tabulka s otevřenou adresací (TRP-izp).
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Filip Hájek (xhajekf00)
 */
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Stav slotu v hashovací tabulce.
 */
typedef enum {
    HT_SLOT_EMPTY,    /**< je prázdný */
    HT_SLOT_OCCUPIED, /**< je obsazen */
    HT_SLOT_DELETED   /**< byl smazán, políčko nezůstane prázdné, zarazilo by
                                         hledání klíčů */
} HTSlotStatus;

/**
 * @brief Slot v hashovací tabulce.
 */
typedef struct {
    char *key;           /**< klíč prvku, je to kopie a vlastněná tabulkou */
    void *data;          /**< ukazatel na data prvku */
    HTSlotStatus status; /**< stav slotu */
} HTSlot;

/**
 * @brief Hashovací tabulka.
 */
typedef struct {
    HTSlot *slots;   /**< pole slotů */
    size_t capacity; /**< kapacita tabulky */
    size_t occupied; /**< počet obsazených slotů, tabulka ji potřebuje pro
                                            rozhodování o rozšíření */
    size_t deleted;  /**< počet smazaných slotů, tabulka ji potřebuje pro
                                            rozhodování o rozšíření */
} HashTable;

/**
 * @brief Vytvoří novou hashovací tabulku s danou kapacitou (velikostí tabulky).
 * @param capacity Požadovaná kapacita, zaokrouhlí se nahoru na nejbližší
 * prvočíslo ze seznamu.
 * @return Ukazatel na novou hashovací tabulku, nebo NULL při chybě alokace
 * paměti.
 */
HashTable *ht_create(size_t capacity);

/**
 * @brief Odstraní hashovací tabulku a uvolní její prostor v paměti.
 * @param ht Ukazatel na hashovací tabulku, může být NULL, pak se nic neděje.
 * @note Data uložená v tabulce se neuvolňují, pouze klíče jsou uvolněny.
 */
void ht_destroy(HashTable *ht);

/**
 * @brief Vloží nový prvek do hashovací tabulky. Pokud klíč už v tabulce je,
 * přepíše se jeho data.
 * @param ht Ukazatel na hashovací tabulku.
 * @param key Klíč prvku.
 * @param data Ukazatel na data prvku.
 * @note Uložená data nejsou kopírována, pouze se uloží ukazatel na ně. A klíč
 * je kopírován a uvolněn při odstranění tabulky.
 * @return true, pokud se prvek úspěšně vložil, false když selže alokace paměti.
 */
bool ht_insert(HashTable *ht, const char *key, void *data);

/**
 * @brief Zjistí, jestli klíč existuje v hashovací tabulce.
 * @param ht Ukazatel na hashovací tabulku.
 * @param key Klíč prvku.
 * @return true, pokud klíč existuje, false jinak.
 */
bool ht_contains(const HashTable *ht, const char *key);

/**
 * @brief Získá data prvku s daným klíčem.
 * @param ht Ukazatel na hashovací tabulku.
 * @param key Klíč prvku.
 * @note NULL může vrátit i existující klíč, jeho data jsou NULL.
 * @note Data uložená v tabulce nejsou kopírována, pouze se vrací ukazatel na
 * ně.
 * @return Ukazatel na data prvku, nebo NULL pokud klíč neexistuje.
 */
void *ht_get(const HashTable *ht, const char *key);

/**
 * @brief Odstraní prvek s daným klíčem z hashovací tabulky.
 * @param ht Ukazatel na hashovací tabulku.
 * @param key Klíč prvku.
 * @note Data uložená v tabulce nejsou uvolněna, pouze klíč je uvolněn. Pokud
 * klíč v tabulce neexistuje, nic se nestane.
 */

void ht_delete(HashTable *ht, const char *key);
/**
 * @brief Provede callback funkci pro každý prvek v hashovací tabulce.
 * @param ht Ukazatel na hashovací tabulku.
 * @param callback Funkce, která se zavolá pro každý prvek, dostane ukazatel na
 * data prvku.
 * @note Prvky jsou procházeny v pořadí, v jakém jsou uloženy v tabulce, což
 * nemusí odpovídat pořadí vložení.
 * @note Callback se volá jen pro obsazená políčka, smazaná políčka přeskočí.
 */
void ht_foreach(const HashTable *ht, void (*callback)(void *data));
#endif
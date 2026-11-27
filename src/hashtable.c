/**
 * @file hashtable.c
 * @brief Implementace hashovací tabulky s otevřenou adresací (TRP-izp).
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Filip Hájek (xhajekf00)
 */

#include "hashtable.h"

#include <stdlib.h>
#include <string.h>

#define PRIME_COUNT (sizeof(primes) / sizeof(primes[0]))

static const size_t primes[] = {7,         17,        37,        79,        163,      331,
                                673,       1361,      2729,      5471,      10949,    21911,
                                43853,     87719,     175447,    350899,    701819,   1403641,
                                2807303,   5614657,   11229331,  22458671,  44917381, 89834777,
                                179669557, 359339171, 718678369, 1437356741};

/**
 * @brief Hashovací funkce pro řetězce, používá algoritmus djb2.
 * @param key Klíč, který se má hashovat.
 * @note 5381 je počáteční hodnota, (hash << 5) + hash je operace, která se
 * používá v algoritmu djb2. (hash << 5) + hash = hash * 33
 * @note djb2, Daniel J. Bernstein, převzato z
 * https://stackoverflow.com/questions/2571683/djb2-hash-function
 * @return Vrací hash hodnotu klíče jako size_t.
 */
static size_t ht_hash(const char *key) {
    size_t hash = 5381;
    int c;

    while ((c = *key++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}
/**
 * @brief Najde nejmenší prvočíslo větší nebo rovno kapacitě ze seznamu
 * prvočísel.
 * @param capacity Požadovaná kapacita.
 * @note Prvočíselná velikost zlepšuje rozptýlení klíčů, takže se klíče lépe
 * rozloží do tabulky.
 * @return Vrací nejmenší prvočíslo větší nebo rovno kapacitě, když je capacity
 * větší než největší prvočíslo v seznamu, tak vrátí poslední prvočíslo v
 * seznamu.
 */
static size_t ht_prime_capacity(size_t capacity) {
    for (size_t i = 0; i < PRIME_COUNT; i++) {
        if (primes[i] >= capacity) {
            return primes[i];
        }
    }
    return primes[PRIME_COUNT - 1];
}

HashTable *ht_create(size_t capacity) {
    HashTable *ht = malloc(sizeof(HashTable));
    if (ht == NULL) {
        return NULL;
    }
    capacity = ht_prime_capacity(capacity);
    ht->capacity = capacity;
    ht->slots = calloc(capacity, sizeof(HTSlot));
    if (ht->slots == NULL) {
        free(ht);
        return NULL;
    }
    ht->occupied = 0;
    ht->deleted = 0;
    return ht;
}

void ht_destroy(HashTable *ht) {
    if (ht == NULL) {
        return;
    }
    for (size_t i = 0; i < ht->capacity; i++) {
        if (ht->slots[i].status == HT_SLOT_OCCUPIED) {
            free(ht->slots[i].key);
        }
    }
    free(ht->slots);
    free(ht);
}
/**
 * @brief Najde slot v hashovací tabulce, který obsahuje daný klíč.
 * @param ht Ukazatel na hashovací tabulku.
 * @param key Klíč, který se má hledat.
 * @note hledá od hash % capacity, pokud nenajde, tak pokračuje lineárně, dokud
 * nenarazí na prázdný slot. Smazané sloty se přeskočí, protože by mohly být
 * klíče za nimi.
 * @return Index slotu, kde je klíč uložen, nebo ht->capacity, pokud klíč není
 * nalezen.
 */
static size_t ht_find_slot(const HashTable *ht, const char *key) {
    size_t index = ht_hash(key) % ht->capacity;
    while (ht->slots[index].status != HT_SLOT_EMPTY) {
        if (ht->slots[index].status == HT_SLOT_OCCUPIED && strcmp(ht->slots[index].key, key) == 0) {
            return index;
        }
        index = (index + 1) % ht->capacity;
    }
    return ht->capacity;
}

bool ht_contains(const HashTable *ht, const char *key) {
    return ht_find_slot(ht, key) != ht->capacity;
}

void *ht_get(const HashTable *ht, const char *key) {
    size_t index = ht_find_slot(ht, key);
    if (index == ht->capacity) {
        return NULL;
    }
    return ht->slots[index].data;
}
/**
 * @brief Zkopíruje klíč do nové paměti.
 * @param key Klíč, který se má zkopírovat.
 * @note Výsledek uvolňuje hashovací tabulka při odstranění slotu.
 * @return Vrací ukazatel na nově vytvořený řetězec, nebo NULL, pokud se alokace
 * nepodaří.
 */
static char *ht_copy_key(const char *key) {
    size_t len = strlen(key);
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        return NULL;
    }
    strcpy(copy, key);
    return copy;
}
/**
 * @brief Změní velikost hashovací tabulky na nové prvočíslo větší než aktuální
 * kapacita.
 * @param ht Ukazatel na hashovací tabulku.
 * @note Při změně velikosti se všechny obsazené sloty přenesou ukazatele na
 * klíče a data do nové tabulky, smazané sloty se ignorují.
 * @note Selhání alokace paměti při změně velikosti způsobí, že se tabulka
 * nezmění a vrátí false.
 * @note Každý prvek se vkládá na novou pozici, protože se hash dělí novou
 * kapacitou.
 * @note Počet smazaných slotů se nuluje, protože se smazané sloty do nové
 * tabulky nepřenášejí.
 * @return Vrací true, pokud se změna velikosti podařila, false pokud selhala
 * alokace paměti.
 */
static bool ht_resize(HashTable *ht) {
    size_t new_capacity = ht_prime_capacity(ht->capacity + 1);
    HTSlot *new_slots = calloc(new_capacity, sizeof(HTSlot));
    if (new_slots == NULL) {
        return false;
    }
    for (size_t i = 0; i < ht->capacity; i++) {
        if (ht->slots[i].status == HT_SLOT_OCCUPIED) {
            size_t index = ht_hash(ht->slots[i].key) % new_capacity;
            while (new_slots[index].status == HT_SLOT_OCCUPIED) {
                index = (index + 1) % new_capacity;
            }
            new_slots[index].key = ht->slots[i].key;
            new_slots[index].data = ht->slots[i].data;
            new_slots[index].status = HT_SLOT_OCCUPIED;
        }
    }
    free(ht->slots);
    ht->slots = new_slots;
    ht->capacity = new_capacity;
    ht->deleted = 0;
    return true;
}

bool ht_insert(HashTable *ht, const char *key, void *data) {
    // hranice 0,7, nasobením obcházíme dělení, abychom se vyhnuli floatům
    if ((ht->occupied + ht->deleted + 1) * 10 > ht->capacity * 7) {
        if (!ht_resize(ht)) {
            return false;
        }
    }
    size_t index = ht_hash(key) % ht->capacity;
    size_t first_deleted = ht->capacity;
    while (ht->slots[index].status != HT_SLOT_EMPTY) {
        if (ht->slots[index].status == HT_SLOT_DELETED && first_deleted == ht->capacity) {
            first_deleted = index;
        } else if (ht->slots[index].status == HT_SLOT_OCCUPIED &&
                   strcmp(ht->slots[index].key, key) == 0) {
            ht->slots[index].data = data;
            return true;
        }
        index = (index + 1) % ht->capacity;
    }
    char *copy = ht_copy_key(key);
    if (copy == NULL) {
        return false;
    }
    if (first_deleted != ht->capacity) {
        index = first_deleted;
        ht->deleted--;
    }
    ht->slots[index].data = data;
    ht->slots[index].key = copy;
    ht->slots[index].status = HT_SLOT_OCCUPIED;
    ht->occupied++;
    return true;
}

void ht_delete(HashTable *ht, const char *key) {
    size_t index = ht_find_slot(ht, key);
    if (index == ht->capacity) {
        return;
    }
    free(ht->slots[index].key);
    ht->slots[index].key = NULL;
    ht->slots[index].status = HT_SLOT_DELETED;
    ht->occupied--;
    ht->deleted++;
}

void ht_foreach(const HashTable *ht, void (*callback)(void *data)) {
    for (size_t i = 0; i < ht->capacity; i++) {
        if (ht->slots[i].status == HT_SLOT_OCCUPIED) {
            callback(ht->slots[i].data);
        }
    }
}

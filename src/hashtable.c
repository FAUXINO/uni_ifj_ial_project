#include "hashtable.h"

#include <stdlib.h>
#include <string.h>

#define PRIME_COUNT (sizeof(primes) / sizeof(primes[0]))

static const size_t primes[] = {
	7,		  17,		37,		  79,		 163,		331,	   673,
	1361,	  2729,		5471,	  10949,	 21911,		43853,	   87719,
	175447,	  350899,	701819,	  1403641,	 2807303,	5614657,   11229331,
	22458671, 44917381, 89834777, 179669557, 359339171, 718678369, 1437356741};

/**djb2, Daniel J. Bernstein, převzato z
 * https://stackoverflow.com/questions/2571683/djb2-hash-function */
static size_t ht_hash(const char* key) {
	size_t hash = 5381;
	int c;

	while ((c = *key++)) {
		hash = ((hash << 5) + hash) + c;
	}
	return hash;
}

static size_t ht_prime_capacity(size_t capacity) {
	for (size_t i = 0; i < PRIME_COUNT; i++) {
		if (primes[i] >= capacity) {
			return primes[i];
		}
	}
	return primes[PRIME_COUNT - 1];
}

HashTable* ht_create(size_t capacity) {
	HashTable* ht = malloc(sizeof(HashTable));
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

void ht_destroy(HashTable* ht) {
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

static size_t ht_find_slot(const HashTable* ht, const char* key) {
	size_t index = ht_hash(key) % ht->capacity;
	while (ht->slots[index].status != HT_SLOT_EMPTY) {
		if (ht->slots[index].status == HT_SLOT_OCCUPIED &&
			strcmp(ht->slots[index].key, key) == 0) {
			return index;
		}
		index = (index + 1) % ht->capacity;
	}
	return ht->capacity;
}

bool ht_contains(const HashTable* ht, const char* key) {
	return ht_find_slot(ht, key) != ht->capacity;
}

void* ht_get(const HashTable* ht, const char* key) {
	size_t index = ht_find_slot(ht, key);
	if (index == ht->capacity) {
		return NULL;
	}
	return ht->slots[index].data;
}

static char* ht_copy_key(const char* key) {
	size_t len = strlen(key);
	char* copy = malloc(len + 1);
	if (copy == NULL) {
		return NULL;
	}
	strcpy(copy, key);
	return copy;
}

static bool ht_resize(HashTable* ht) {
	size_t new_capacity = ht_prime_capacity(ht->capacity + 1);
	HTSlot* new_slots = calloc(new_capacity, sizeof(HTSlot));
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

bool ht_insert(HashTable* ht, const char* key, void* data) {
	// hranice 0,7, nasobením obcházíme dělení, abychom se vyhnuli floatům
	if ((ht->occupied + ht->deleted + 1) * 10 > ht->capacity * 7) {
		if (!ht_resize(ht)) {
			return false;
		}
	}
	size_t index = ht_hash(key) % ht->capacity;
	size_t first_deleted = ht->capacity;
	while (ht->slots[index].status != HT_SLOT_EMPTY) {
		if (ht->slots[index].status == HT_SLOT_DELETED &&
			first_deleted == ht->capacity) {
			first_deleted = index;
		} else if (ht->slots[index].status == HT_SLOT_OCCUPIED &&
				   strcmp(ht->slots[index].key, key) == 0) {
			ht->slots[index].data = data;
			return true;
		}
		index = (index + 1) % ht->capacity;
	}
	char* copy = ht_copy_key(key);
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

void ht_delete(HashTable* ht, const char* key) {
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

void ht_foreach(const HashTable* ht, void (*callback)(void* data)) {
	for (size_t i = 0; i < ht->capacity; i++) {
		if (ht->slots[i].status == HT_SLOT_OCCUPIED) {
			callback(ht->slots[i].data);
		}
	}
}

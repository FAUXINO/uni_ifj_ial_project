#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <stdbool.h>
#include <stddef.h>

typedef enum { HT_SLOT_EMPTY, HT_SLOT_OCCUPIED, HT_SLOT_DELETED } HTSlotStatus;

typedef struct {
	char* key;
	void* data;
	HTSlotStatus status;
} HTSlot;

typedef struct {
	HTSlot* slots;
	size_t capacity;
	size_t occupied;
	size_t deleted;
} HashTable;

HashTable* ht_create(size_t capacity);
void ht_destroy(HashTable* ht);

bool ht_insert(HashTable* ht, const char* key, void* data);
bool ht_contains(const HashTable* ht, const char* key);

void* ht_get(const HashTable* ht, const char* key);
void ht_delete(HashTable* ht, const char* key);
void ht_foreach(const HashTable* ht, void (*callback)(void* data));
#endif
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
static size_t ht_hash(const char* key)
{
	size_t hash = 5381;
	int c;

	while ((c = *key++)) hash = ((hash << 5) + hash) + c;

	return hash;
}

static size_t ht_prime_capacity(size_t capacity)
{
	for (size_t i = 0; i < PRIME_COUNT; i++)
	{
		if (primes[i] >= capacity)
		{
			return primes[i];
		}
	}
	return primes[PRIME_COUNT - 1];
}

HashTable* ht_create(size_t capacity)
{
	HashTable* ht = malloc(sizeof(HashTable));
	if (ht == NULL)
	{
		return NULL;
	}
	capacity = ht_prime_capacity(capacity);
	ht->capacity = capacity;
	ht->slots = calloc(capacity, sizeof(HTSlot));
	if (ht->slots == NULL)
	{
		free(ht);
		return NULL;
	}
	ht->occupied = 0;
	ht->deleted = 0;
	return ht;
}

void ht_destroy(HashTable* ht)
{
	if (ht == NULL)
	{
		return;
	}
	for (size_t i = 0; i < ht->capacity; i++)
	{
		if (ht->slots[i].status == HT_SLOT_OCCUPIED)
		{
			free(ht->slots[i].key);
		}
	}
	free(ht->slots);
	free(ht);
}
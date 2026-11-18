// Projekt: Implementace prekladace imperativniho jazyka IFJ26
// Soubor:  test_hashtable.c
// Vygenerovano AI (Claude). Prompt: "Napis mi test na hashovaci tabulku,
// at zkontroluje vkladani, hledani, mazani a zvetsovani tabulky."
#include <stdio.h>
#include <string.h>
#include "hashtable.h"

static int sum = 0;

static void add(void *data)
{
    sum += *(int *)data;
}

int main()
{
    HashTable *ht = ht_create(7);
    int a = 1, b = 2, c = 3;

    ht_insert(ht, "a", &a);
    ht_insert(ht, "b", &b);
    if (ht_get(ht, "a") != &a || ht_get(ht, "b") != &b || ht_get(ht, "x") != NULL)
    {
        printf("spatne nalezeni\n");
        return 1;
    }

    ht_insert(ht, "a", &c); // stejny klic prepise hodnotu
    if (ht_get(ht, "a") != &c || ht->occupied != 2)
    {
        printf("spatne prepsani\n");
        return 1;
    }

    ht_delete(ht, "a");
    if (ht_contains(ht, "a") || !ht_contains(ht, "b") || ht->occupied != 1)
    {
        printf("spatne smazani\n");
        return 1;
    }

    // hodne klicu, tabulka se musi zvetsit a nic neztratit
    char key[16];
    for (int i = 0; i < 100; i++)
    {
        snprintf(key, sizeof key, "klic%d", i);
        ht_insert(ht, key, &a);
    }
    for (int i = 0; i < 100; i++)
    {
        snprintf(key, sizeof key, "klic%d", i);
        if (ht_get(ht, key) != &a)
        {
            printf("po zvetseni chybi %s\n", key);
            return 1;
        }
    }

    sum = 0;
    ht_foreach(ht, add); // b (2) + 100x a (1)
    if (sum != 102)
    {
        printf("spatny foreach: %d\n", sum);
        return 1;
    }

    ht_destroy(ht);
    printf("ok\n");
    return 0;
}

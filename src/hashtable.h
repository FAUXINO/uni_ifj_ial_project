#include <stddef.h>
#include <stdbool.h>
typedef enum{
    HTPS_PRAZDNE,
    HTPS_OBSAZENE,
    HTPS_SMAZANE
} HTPoleStatus;

typedef struct{
    char *klic;
    void *data;
    HTPoleStatus status;
} HTPole;

typedef struct{
    HTPole *pole;
    size_t velikost;
    size_t obsazeno;
    size_t smazano;
} HashTable;

HashTable *ht_vytvor(size_t velikost);
void ht_zrus(HashTable *ht);

bool ht_vloz(HashTable *ht, const char *klic, void *data);
bool ht_hledej(const HashTable *ht, const char *klic);

void *ht_ziskej(const HashTable *ht, const char *klic);
void ht_smaz(HashTable *ht, const char *klic);
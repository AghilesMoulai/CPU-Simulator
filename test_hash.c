#include <stdio.h>
#include "hashmap.h"

int main() {
    HashMap *map = hashmap_create();
    if (!map) {
        printf("Erreur de création de la table de hachage\n");
        return -1;
    }

    int value = 42;
    hashmap_insert(map, "key1", &value);

    int *retrieved = hashmap_get(map, "key1");
    if (retrieved) {
        printf("Valeur associée à 'key1': %d\n", *retrieved);
    }

    hashmap_remove(map, "key1");
    retrieved = hashmap_get(map, "key1");
    if (!retrieved) {
        printf("Clé 'key1' supprimée.\n");
    }

    hashmap_destroy(map);
    return 0;
}

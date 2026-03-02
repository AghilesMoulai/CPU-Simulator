#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hashmap.h"


//EXO 1

unsigned long simple_hash(const char *str) {

    /*On a opté pour l'utilisation de la fonction de hachage dite djb2 attribuée à Daniel J.Bernstein */

    // on initialise l'indice a 5381 (par convention est l'indice qui repartit le mieux les valeurs)
    unsigned long indice = 5381;

    // on parcourt la chaîne de caractères et on multipli par 33
    while (*str) {
        indice = (indice * 33) + *str;
        str++;
    }

    // finalisation de la valeur de hachage
    return indice % TABLE_SIZE;
}

HashMap *hashmap_create() {
    /* on crée une table de hachage en allouant TABLE_SIZE d'éléments*/

    // on alloue de la mémoire pour la structure HashMap
    HashMap *map = (HashMap *)malloc(sizeof(HashMap));
    if (!map) return NULL;

    // on initialise la taille de la table
    map->size = TABLE_SIZE;

    // on alloue de la mémoire pour le tableau de HashEntry
    map->table = (HashEntry *)calloc(TABLE_SIZE, sizeof(HashEntry));
    if (!map->table) {
        free(map);
        return NULL;
    }

    return map;
}

int hashmap_insert(HashMap *map, const char *key, void *value) {
    unsigned long index = simple_hash(key);

    for (int i = 0; i < map->size; i++) {
        int pos = (index + i) % map->size;

        char *current_key = map->table[pos].key;

        // Cas : la clé existe déjà → on met juste à jour la value
        if (current_key && current_key != TOMBSTONE) {
            if (strcmp(current_key, key) == 0)
            {
                if (map->table[pos].value && map->table[pos].value != TOMBSTONE)
                {
                    free(map->table[pos].value);
                }
                map->table[pos].value = value;
                return 1;
            }
        }

        // Cas : emplacement vide ou supprimé → on insère une nouvelle entrée
        if (map->table[pos].key == NULL || map->table[pos].key == TOMBSTONE) {
            map->table[pos].key = strdup(key);
            if (!map->table[pos].key) return 0;

            map->table[pos].value = value;
            return 1;
        }
    }

    // Table pleine
    return 0;
}


void *hashmap_get(HashMap *map, const char *key) {
    /* on récupère la valeur associée à une clé dans la table de hachage */

    unsigned long index = simple_hash(key);
    for (int i = 0; i < map->size; i++) {
        int pos = (index + i) % map->size;
        if (map->table[pos].key == NULL) return NULL;
        if (map->table[pos].key != TOMBSTONE && strcmp(map->table[pos].key, key) == 0) {
            return map->table[pos].value;
        }
    }
    return NULL;
}

int hashmap_remove(HashMap *map, const char *key) {
    /* on supprime une valeur dans la table de hachage en utilisant la fonction de hachage simple */

    unsigned long index = simple_hash(key);
    for (int i = 0; i < map->size; i++) {
        int pos = (index + i) % map->size;
        if (map->table[pos].key == NULL) return 0;
        if (map->table[pos].key != TOMBSTONE && strcmp(map->table[pos].key, key) == 0) {
            free(map->table[pos].key);
            map->table[pos].key = TOMBSTONE;
            map->table[pos].value = NULL;
            return 1;
        }
    }
    return 0;
}

void hashmap_destroy(HashMap *map) {
    /* on libère la mémoire allouée pour la table de hachage */

    for (int i = 0; i < map->size; i++) {
        if (map->table[i].key != NULL && map->table[i].key != TOMBSTONE) {
            free(map->table[i].key);
        }
    }
    free(map->table);
    free(map);
}
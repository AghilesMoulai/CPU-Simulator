#include <stdio.h>
#include <stdlib.h>
#include "memory.h"

// Affiche la liste des segments libres
void afficher_free_list(MemoryHandler *handler) {
    Segment *curr = handler->free_list;
    printf("Free list :\n");
    while (curr) {
        printf("  -> [%d, %d)\n", curr->start, curr->size);
        curr = curr->next;
    }
    printf("\n");
}

int main() {
    printf("Initialisation de la mémoire de taille 1024\n");
    MemoryHandler *handler = memory_init(1024);
    if(!handler)
    {
        return 0;
    }

    afficher_free_list(handler);

    printf("Allocation de 'data' à l'adresse 200 (taille 100)...\n");
    create_segment(handler, "data", 200, 100);
    afficher_free_list(handler);

    printf("Allocation de 'stack' à l'adresse 0 (taille 50)...\n");
    create_segment(handler, "stack", 0, 50);
    afficher_free_list(handler);

    printf("Libération de 'data'...\n");
    remove_segment(handler, "data");
    afficher_free_list(handler);

    printf("Libération de 'stack'...\n");
    remove_segment(handler, "stack");
    afficher_free_list(handler);

    free_memory(handler);
}

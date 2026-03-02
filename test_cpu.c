#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

// On suppose que toutes les fonctions d'adressage sont déjà implémentées

CPU *setup_test_environment() {
    CPU *cpu = cpu_init(1024);
    if (!cpu) {
        printf("Erreur : CPU initialization failed\n");
        return NULL;
    }

    // Initialiser les registres
    int *ax = hashmap_get(cpu->context, "AX");
    int *bx = hashmap_get(cpu->context, "BX");
    int *cx = hashmap_get(cpu->context, "CX");
    int *dx = hashmap_get(cpu->context, "DX");

    *ax = 3;
    *bx = 6;
    *cx = 100;
    *dx = 0;

    // Créer le segment DS si nécessaire
    if (!hashmap_get(cpu->memory_handler->allocated, "DS")) {
        create_segment(cpu->memory_handler, "DS", 0, 20);
    }

    // Initialiser DS avec des valeurs : [0] = 5, [1] = 15, [2] = 25, ...
    for (int i = 0; i < 10; i++) {
        int *value = malloc(sizeof(int));
        *value = i * 10 + 5;
        store(cpu->memory_handler, "DS", i, value);
    }

    printf("Test environment initialized.\n");
    return cpu;
}

int main(/*int argc, char *argv[]*/) {
    /*if (argc < 2) {
        printf("Usage : %s fichier.asm\n", argv[0]);
        return 1;
    }

    const char *filename = argv[1];*/
    const char *filename = "program.asm";

    // Étape 1 : Analyse du fichier assembleur
    ParserResult *result = parse(filename);
    if (!result) {
        printf("Erreur lors de l'analyse du fichier.\n");
        return 1;
    }

    // Étape 2 : Résolution des constantes (remplace les noms par adresses)
    resolve_constants(result);

    // Étape 3 : Initialisation du CPU (1024 unités de mémoire par défaut)
    CPU *cpu = cpu_init(1024);
    if (!cpu) {
        printf("Erreur lors de l'initialisation du CPU.\n");
        free_parser_result(result);
        return 1;
    }

    // Étape 4 : Allocation du segment de données
    allocate_variables(cpu, result->data_instructions, result->data_count);

    // Étape 5 : Allocation du segment de code
    allocate_code_segment(cpu, result->code_instructions, result->code_count);

    // Étape 6 : Exécution du programme
    run_program(cpu);

    // Étape 7 : Nettoyage mémoire
    cpu_destroy(cpu);
    free_parser_result(result);

    return 0;
}
#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage : %s fichier.asm\n", argv[0]);
        return 1;
    }

    const char *filename = argv[1];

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
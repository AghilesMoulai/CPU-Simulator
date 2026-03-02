#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

int main() {
    const char *filename = "program.asm";  // Ton fichier assembleur

    ParserResult *result = parse(filename);
    if (!result) {
        fprintf(stderr, "Erreur lors de l'analyse du fichier.\n");
        return 1;
    }

    printf("=== DATA INSTRUCTIONS ===\n");
    for (int i = 0; i < result->data_count; i++) {
        Instruction *instr = result->data_instructions[i];
        printf("%s %s %s\n", instr->mnemonic, instr->operand1, instr->operand2);
    }

    printf("\n=== CODE INSTRUCTIONS ===\n");
    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];
        printf("%s %s %s\n", instr->mnemonic, instr->operand1, instr->operand2);
    }

    printf("\n=== LABELS ===\n");
    for (int i = 0; i < result->labels->size; i++) {
        HashEntry entry = result->labels->table[i];
        if (entry.key && entry.key != TOMBSTONE) {
            printf("%s -> %d\n", entry.key, *((int *)entry.value));
        }
    }

    printf("\n=== MEMORY LOCATIONS ===\n");
    for (int i = 0; i < result->memory_locations->size; i++) {
        HashEntry entry = result->memory_locations->table[i];
        if (entry.key && entry.key != TOMBSTONE) {
            printf("%s -> %d\n", entry.key, *((int *)entry.value));
        }
    }

    free_parser_result(result);
    return 0;
}

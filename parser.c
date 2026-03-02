#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "memory.h"
int memory_index = 0;

// Q3.1 : Analyse une ligne .DATA
Instruction *parse_data_instruction(const char *line, HashMap *memory_locations) {
    char *temp = strdup(line);
    char *saveptr;

    // On utilise strtok_r pour gérer la séparation de la chaine de caracteres "line"
    char *mnemonic = strtok_r(temp, " ", &saveptr);
    char *operand1 = strtok_r(NULL, " ", &saveptr);
    char *operand2 = strtok_r(NULL, "", &saveptr);

    // Vérification de la validité des opérandes
    if (!mnemonic || !operand1 || !operand2) {
        free(temp);
        return NULL;
    }

    // allocation de la structure Instruction
    Instruction *instr = malloc(sizeof(Instruction));
    instr->mnemonic = strdup(mnemonic);
    instr->operand1 = strdup(operand1);
    instr->operand2 = strdup(operand2);

    // Compter le nombre de valeurs (ex: "5,6,7,8" → 4)
    int count = 1;
    for (char *p = operand2; *p; p++) {
        if (*p == ',') count++;
    }

    hashmap_insert(memory_locations, mnemonic, (void*)(long)memory_index);
    memory_index += count;

    // liberation du pointeur temporaire
    free(temp);

    // On retourne l'instruction
    return instr;
}

// Q3.2 : Analyse une ligne .CODE
Instruction *parse_code_instruction(const char *line, HashMap *labels, int code_count) {
    char *temp = strdup(line);
    char *saveptr;

    char *label_or_mnemo = strtok_r(temp, " ", &saveptr);
    char *mnemonic = NULL;
    char *rest = NULL;

    if (strchr(label_or_mnemo, ':')) {
        char* trimmed_label = trim(label_or_mnemo);
        label_or_mnemo[strlen(trimmed_label) - 1] = '\0';
        hashmap_insert(labels, trimmed_label, (void *)(long)code_count);

        mnemonic = strtok_r(NULL, " ", &saveptr);
        rest = strtok_r(NULL, "", &saveptr);
    } else {
        mnemonic = label_or_mnemo;
        rest = strtok_r(NULL, "", &saveptr);
    }

    char *op1 = NULL;
    char *op2 = NULL;
    if (rest) {
        op1 = strtok_r(rest, ",", &saveptr);
        op2 = strtok_r(NULL, ",", &saveptr);
    }

    Instruction *instr = malloc(sizeof(Instruction));
    instr->mnemonic = mnemonic ? strdup(trim(mnemonic)): NULL;
    instr->operand1 = op1 ? strdup(trim(op1)) : NULL;
    instr->operand2 = op2 ? strdup(trim(op2)) : NULL;

    //free(label_or_mnemo);
    free(temp);
    return instr;
}


// Q3.3 : Analyse un fichier complet .DATA/.CODE
ParserResult *parse(const char *filename) {
    // Ouverture du fichier
    FILE *file = fopen(filename, "r");
    // Vérification de l'ouverture du fichier
    if (!file) {
        fprintf(stderr, "Error opening file: %s\n", filename);
        return NULL;
    }

    // Initialisation de la structure ParserResult
    ParserResult *result = malloc(sizeof(ParserResult));
    result->data_instructions = NULL;
    result->data_count = 0;
    result->code_instructions = NULL;
    result->code_count = 0;
    result->labels = hashmap_create();
    result->memory_locations = hashmap_create();

    // Initialisation du buffer de lecture
    char line[256];
    int in_data = 0, in_code = 0;

    // Lecture du fichier ligne par ligne
    while (fgets(line, sizeof(line), file)) {
        // si on trouve une ligne .DATA ou .CODE, on change le mode
        if (line[0] == '.' && strstr(line, ".DATA")) {
            in_data = 1;
            in_code = 0;
            continue;
        }
        if (line[0] == '.' && strstr(line, ".CODE")) {
            in_data = 0;
            in_code = 1;
            continue;
        }

        // si on trouve une ligne vide ou un commentaire, on l'ignore
        if (line[0] == '\n' || line[0] == ';') continue;

        // si on est dans la section .DATA, on parse une instruction de données
        // sinon, on parse une instruction de code
        if (in_data) {
            Instruction *instr = parse_data_instruction(line, result->memory_locations);
            if (instr) {
                result->data_instructions = realloc(result->data_instructions, (result->data_count + 1) * sizeof(Instruction *));
                result->data_instructions[result->data_count++] = instr;
            }
        } else if (in_code) {
            Instruction *instr = parse_code_instruction(line, result->labels, result->code_count);
            if (instr) {
                result->code_instructions = realloc(result->code_instructions, (result->code_count + 1) * sizeof(Instruction *));
                result->code_instructions[result->code_count++] = instr;
            }
        }
    }

    // fermeture du fichier
    fclose(file);

    // on retourne le résultat
    return result;
}

// Q3.5 : Libère toute la mémoire de la structure ParserResult
void free_parser_result(ParserResult *result) {
    if (!result) return;

    // Libération des instructions .DATA
    for (int i = 0; i < result->data_count; i++) {
        Instruction *instr = result->data_instructions[i];
        if (instr) {
            free(instr->mnemonic);
            free(instr->operand1);
            free(instr->operand2);
            free(instr);
        }
    }
    free(result->data_instructions);

    // Ne pas libérer les instructions .CODE ici; elles sont prises en compte dans cpu_destroy
    free(result->code_instructions);

    // Libération des labels
    for (int i = 0; i < result->labels->size; i++) {
        HashEntry entry = result->labels->table[i];
        if (entry.key && entry.key != TOMBSTONE) free(entry.key);
    }
    free(result->labels->table);
    free(result->labels);

    // Libération des emplacements mémoire
    for (int i = 0; i < result->memory_locations->size; i++) {
        HashEntry entry = result->memory_locations->table[i];
        if (entry.key && entry.key != TOMBSTONE) free(entry.key);
    }
    free(result->memory_locations->table);
    free(result->memory_locations);

    free(result);
}



char *trim(char *str)
{
    while (*str == ' ' || *str == '\t' || *str == '\r') str++;

    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n'))
    {
        *end = '\0';
        end--;
    }
    return str;
}

int search_and_replace(char **str, HashMap *values)
{
    if(!str || !*str || !values) return 0;

    int replaced = 0;
    char *input = *str;

    // iteration sur les clés de la hashmap
    for (int i=0; i< values->size; i++)
    {
        if(values->table[i].key && values->table[i].key != TOMBSTONE)
        {
            char *key = values->table[i].key;
            int value = (int) (long)values->table[i].value;

            // trouver une potentielle occurence de la clé dans la chaine d'entrée
            char *substr = strstr(input, key);
            if(substr)
            {
                // construire un buffer de remplacement
                char replacement[64];
                snprintf(replacement, sizeof(replacement), "%d", value);

                // calculer la nouvelle taille de la chaine
                int key_len = strlen(key);
                int repl_len = strlen(replacement);
                //int remain_len = strlen(substr + key_len);

                // Creer une nouvelle chaine de remplacement
                char *new_str = malloc(strlen(input) - key_len + repl_len + 1);
                strncpy(new_str, input, substr - input);
                new_str[substr - input] = '\0';
                strcat(new_str, replacement);
                strcat(new_str, substr + key_len);

                // Libérer l'ancienne chaine
                free(input);
                *str = new_str;
                input = new_str;

                replaced = 1;
            }
        }
    }

    // trim the final string
    if(replaced)
    {
        char *trimmed = trim(input);
        if(trimmed != input)
        {
            memmove(input, trimmed, strlen(trimmed) + 1);
        }

    }

    return replaced;
}

int search_and_replace_with_brackets(char **str, HashMap *values)
{
    if(!str || !*str || !values) return 0;

    int replaced = 0;
    char *input = *str;

    // iteration sur les clés de la hashmap
    for (int i=0; i< values->size; i++)
    {
        if(values->table[i].key && values->table[i].key != TOMBSTONE)
        {
            char *key = values->table[i].key;
            int value = (int) (long)values->table[i].value;

            // trouver une potentielle occurence de la clé dans la chaine d'entrée
            char *substr = strstr(input, key);
            if(substr)
            {
                // construire un buffer de remplacement
                char replacement[64];
                snprintf(replacement, sizeof(replacement), "[%d]", value);

                // calculer la nouvelle taille de la chaine
                int key_len = strlen(key);
                int repl_len = strlen(replacement);
                //int remain_len = strlen(substr + key_len);

                // Creer une nouvelle chaine de remplacement
                char *new_str = malloc(strlen(input) - key_len + repl_len + 1);
                strncpy(new_str, input, substr - input);
                new_str[substr - input] = '\0';
                strcat(new_str, replacement);
                strcat(new_str, substr + key_len);

                // Libérer l'ancienne chaine
                free(input);
                *str = new_str;
                input = new_str;

                replaced = 1;
            }
        }
    }

    // trim the final string
    if(replaced)
    {
        char *trimmed = trim(input);
        if(trimmed != input)
        {
            memmove(input, trimmed, strlen(trimmed) + 1);
        }
    }

    return replaced;
}
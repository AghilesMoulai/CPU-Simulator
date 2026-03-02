#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include <limits.h>
#include "cpu.h"
#include "memory.h"
#include "hashmap.h"
#include "parser.h"

// Q4.1 : Initialisation de la CPU
CPU *cpu_init(int memory_size)
{
    CPU *cpu = (CPU *)malloc(sizeof(CPU));
    if (!cpu) return NULL;

    cpu->memory_handler = memory_init(memory_size);

    if (!cpu->memory_handler) {
        free(cpu);
        return NULL;
    }

    cpu->context = hashmap_create();
    if (!cpu->context) {
        free(cpu->memory_handler);
        free(cpu);
        return NULL;
    }

    cpu->constant_pool = hashmap_create();
    if (!cpu->constant_pool) {
        hashmap_destroy(cpu->context);
        free_memory(cpu->memory_handler);
        free(cpu);
        return NULL;
    }

    // Initialisation des registres
    char *registers[] = {"AX", "BX", "CX", "DX"};
    for (int i = 0; i < 4; i++) {
        int *value = malloc(sizeof(int));
        *value = 0;
        hashmap_insert(cpu->context, registers[i], value);
    }

    int *ip = malloc(sizeof(int)); *ip = 0;
    int *zf = malloc(sizeof(int)); *zf = 0;
    int *sf = malloc(sizeof(int)); *sf = 0;

    // Initialisation de IP, ZF, SF
    char *ip_key = strdup("IP");
    char *zf_key = strdup("ZF");
    char *sf_key = strdup("SF");

    hashmap_insert(cpu->context, ip_key, ip);
    hashmap_insert(cpu->context, zf_key, zf);
    hashmap_insert(cpu->context, sf_key, sf);

    free(ip_key);
    free(zf_key);
    free(sf_key);

    // Exercice 7.1: Stack Segment SS de taille 128
    int ss_start = memory_size - 128;
    create_segment(cpu->memory_handler, "SS", ss_start, 128);

    // Registres SP et BP initialisés au sommet de la pile
    int *sp = malloc(sizeof(int)); 
    *sp = ss_start + 128;  // pile grandit vers le bas
    int *bp = malloc(sizeof(int)); 
    *bp = ss_start + 128;

    char *sp_key = strdup("SP");
    char *bp_key = strdup("BP");
    hashmap_insert(cpu->context, sp_key, sp);
    hashmap_insert(cpu->context, bp_key, bp);
    free(sp_key);
    free(bp_key);

    // Initialisation du extreme segment ES
    int *es = malloc(sizeof(int)); 
    *es = -1;
    char *es_key = strdup("ES");
    hashmap_insert(cpu->context, es_key, es);
    free(es_key);

    return cpu;
}

// Q4.2 : Libération de la mémoire de la CPU
void cpu_destroy(CPU *cpu) {
    if (!cpu) return;

    // liberation du segment CS
    {
        Segment *csSeg = (Segment*)hashmap_get(cpu->memory_handler->allocated, "CS");
        if (csSeg) {
            for (int i = 0; i < csSeg->size; ++i) {
                int idx = csSeg->start + i;
                Instruction *instr = (Instruction*)cpu->memory_handler->memory[idx];
                if (instr) {
                    free(instr->mnemonic);
                    if (instr->operand1) free(instr->operand1);
                    if (instr->operand2) free(instr->operand2);
                    free(instr);
                    cpu->memory_handler->memory[idx] = NULL;
                }
            }
            remove_segment(cpu->memory_handler, "CS");
        }
    }

    // liberation des registres context
    if (cpu->context) {
        for (int i = 0; i < cpu->context->size; ++i) {
            HashEntry e = cpu->context->table[i];
            if (e.key && e.key != TOMBSTONE) free(e.key);
            if (e.value && e.value != TOMBSTONE) free(e.value);
        }
        free(cpu->context->table);
        free(cpu->context);
    }

    // liberation des pools de constantes
    if (cpu->constant_pool) {
        for (int i = 0; i < cpu->constant_pool->size; ++i) {
            HashEntry e = cpu->constant_pool->table[i];
            if (e.key && e.key != TOMBSTONE) free(e.key);
            if (e.value && e.value != TOMBSTONE) free(e.value);
        }
        free(cpu->constant_pool->table);
        free(cpu->constant_pool);
    }

    // liberation du reste de la memoire
    free_memory(cpu->memory_handler);

    // liberation de la structure
    free(cpu);
}



// Q4.3 : Stockage d'une donnée
void *store(MemoryHandler *handler, const char *segment_name, int pos, void *data) 
{
    if (!handler || !segment_name || !data) return NULL;

    Segment *segment = hashmap_get(handler->allocated, segment_name);
    if (!segment || pos < 0 || pos >= segment->size) return NULL;

    int index = segment->start + pos;
    handler->memory[index] = data;
    return handler->memory[index];
}

// Q4.4 : Chargement d'une donnée
void *load(MemoryHandler *handler, const char *segment_name, int pos) 
{
    if (!handler || !segment_name) return NULL;

    Segment *segment = hashmap_get(handler->allocated, segment_name);
    if (!segment || pos < 0 || pos >= segment->size) return NULL;

    return handler->memory[segment->start + pos];
}

// Q4.5 : Allocation dynamique des variables
void allocate_variables(CPU *cpu, Instruction **data_instructions, int data_count) {
    if (!cpu || !cpu->memory_handler || !data_instructions) return;

    int total_size = 0;
    for (int i = 0; i < data_count; i++) {
        char *values = strdup(data_instructions[i]->operand2); // ex: "5,6,7"
        char *token = strtok(values, ",");
        while (token) {
            total_size++;
            token = strtok(NULL, ",");
        }
        free(values);
    }
    create_segment(cpu->memory_handler, "DS", 0, total_size);

    int offset = 0;
    for (int i = 0; i < data_count; i++) {
        char *values = strdup(data_instructions[i]->operand2);
        char *token = strtok(values, ",");
        while (token) {
            int *value = malloc(sizeof(int));
            *value = atoi(token);
            store(cpu->memory_handler, "DS", offset, value);
            offset++;
            token = strtok(NULL, ",");
        }
        free(values);
    }

}


// Q4.6 : Affichage du segment de données
void print_data_segment(CPU *cpu) 
{
    if (!cpu || !cpu->memory_handler) return;

    Segment *seg = hashmap_get(cpu->memory_handler->allocated, "DS");
    if (!seg) {
        printf("Segment DS non trouvé.\n");
        return;
    }

    printf("Segment DS [%d - %d] :\n", seg->start, seg->start + seg->size - 1);
    for (int i = 0; i < seg->size; i++) {
        int index = seg->start + i;
        void *ptr = cpu->memory_handler->memory[index];

        printf("  [%d] -> ", i);
        if (ptr) {
            int value = *((int *)ptr);
            printf("%d\n", value);
        } else {
            printf("NULL\n");
        }
    }
}

// regex pour matcher les instructions
int matches(const char *pattern, const char *string)
{
    regex_t regex;
    int result = regcomp(&regex, pattern, REG_EXTENDED);
    if (result) {
        fprintf(stderr, "Could not compile regex for pattern: %s\n", pattern);
        return 0;
    }

    result = regexec(&regex, string, 0, NULL, 0);
    regfree(&regex);
    return result == 0;
}

// Q5.2 : Adressage immédiat
void *immediate_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;

    // Regex : entier (positif ou négatif)
    if (matches("^-?[0-9]+$", operand)) {
        void *val = hashmap_get(cpu->constant_pool, operand);
        if (val) return val;

        int *data = malloc(sizeof(int));
        *data = atoi(operand);
        hashmap_insert(cpu->constant_pool, operand, data);
        return data;
    }

    return NULL;
}


// Q5.3 : Adressage registre
void *register_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;

    // Vérifie si l'opérande est un registre
    if (strcmp(operand, "AX") == 0 || strcmp(operand, "BX") == 0 ||
        strcmp(operand, "CX") == 0 || strcmp(operand, "DX") == 0) {
        return hashmap_get(cpu->context, operand);
    }

    return NULL;
}


// Q5.4 : Adressage memoire directe
void *memory_direct_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;

    // Vérifie que operand est bien du type "[nombre]"
    if (!matches("^\\[[0-9]+\\]$", operand)) {
        return NULL;
    }

    // Extraire le nombre à l’intérieur des crochets
    int index = atoi(operand + 1); // skip le premier caractère '['

    // Cherche le segment "DS"
    Segment *ds = hashmap_get(cpu->memory_handler->allocated, "DS");
    if (!ds) return NULL;

    // Vérifie que l'index est bien dans les bornes
    if (index < 0 || index >= ds->size) {
        return NULL;
    }

    // Retourne la case mémoire correspondante
    return cpu->memory_handler->memory[ds->start + index];
}

// Q5.5 : Adressage indirect avec registres
void *register_indirect_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    regex_t regex;
    // on cherche un crochet ouvrant, deux lettres, et un crochet fermant
    if (regcomp(&regex, "^\\[([A-Z]{2})\\]$", REG_EXTENDED) != 0)
        return NULL;
    regmatch_t m[2];
    int r = regexec(&regex, operand, 2, m, 0);
    regfree(&regex);
    if (r != 0) return NULL;

    // Extraire le nom du registre, ex. "AX"
    char regName[3] = {0};
    int len = m[1].rm_eo - m[1].rm_so;
    memcpy(regName, operand + m[1].rm_so, len);

    // Récupérer la valeur du registre
    int *regVal = (int *)hashmap_get(cpu->context, regName);
    if (!regVal) return NULL;
    int addr = *regVal;

    // Vérifier que l'adresse est dans DS
    Segment *ds = (Segment *)hashmap_get(cpu->memory_handler->allocated, "DS");
    if (!ds || addr < 0 || addr >= ds->size ) return NULL;

    // Charger la donnée
    return load(cpu->memory_handler, "DS", addr);
}

// Q5.6 : Simulation de l'instruction MOV
void handle_MOV(CPU *cpu, void *src, void *dest)
{
    if (!cpu || !src || !dest) return;
    
    *((int *)dest) = *((int *)src);
}

// Q5.8 : Résolution de l'adressage
void *resolve_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;

    char *trimmed = strdup(operand);
    char *operand_copy = trim(trimmed);
    void *value = NULL;

    // Adressage immédiat
    value = immediate_addressing(cpu, operand_copy);
    if (value) { free(trimmed); return value; }

    // Adressage par registre
    value = register_addressing(cpu, operand_copy);
    if (value) { free(trimmed); return value; }

    // Adressage direct
    value = memory_direct_addressing(cpu, operand_copy);
    if (value) { free(trimmed); return value; }

    // Adressage indirect par registre
    value = register_indirect_addressing(cpu, operand_copy);
    if (value) { free(trimmed); return value; }

    // Adressage segmenté
    value = segment_override_addressing(cpu, operand_copy);
    if (value) { free(trimmed); return value; }

    // Aucun
    printf("[ERREUR] resolve_addressing ne peut pas résoudre : %s\n", operand);
    free(trimmed);
    return NULL;
}


// Q6.1: remplacer les variables par leurs adresse dans DS et le etiauettes par leur adresse dans le CS
int resolve_constants(ParserResult *result) {
    if (!result) return 0;
    int replacements = 0;

    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];

        // Pour operand1
        if (instr->operand1) {
            char *temp = strdup(instr->operand1);

            if (search_and_replace_with_brackets(&temp, result->memory_locations) ||
                search_and_replace(&temp, result->labels)) {
                free(instr->operand1);
                instr->operand1 = temp;
                replacements++;
            } else {
                free(temp);  // pas utilisé finalement
            }
        }

        // Pour operand2
        if (instr->operand2) {
            char *temp = strdup(instr->operand2);

            if (search_and_replace_with_brackets(&temp, result->memory_locations) ||
                search_and_replace(&temp, result->labels)) {
                free(instr->operand2);
                instr->operand2 = temp;
                replacements++;
            } else {
                free(temp);
            }
        }
    }

    return replacements;
}

// Q6.3 : allouer CS
void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count) {
    if (!cpu || !code_instructions || code_count <= 0) return;

    // 1. Créer le segment CS
    int start = cpu->memory_handler->free_list->start;
    create_segment(cpu->memory_handler, "CS", start, code_count);

    // 2. Stocker les instructions
    for (int i = 0; i < code_count; i++) {
        store(cpu->memory_handler, "CS", i, code_instructions[i]);
    }

    // 3. Initialiser IP
    int *ip = hashmap_get(cpu->context, "IP");
    if (!ip) {
        ip = malloc(sizeof(int));
        hashmap_insert(cpu->context, "IP", ip);
    }
    *ip = 0;
}

// Q6.4 : Execute une instruction selon le mnemonique
int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest) {
    if (!cpu || !instr || !instr->mnemonic) return -1;
    const char *m = instr->mnemonic;

    int *ip = (int *)hashmap_get(cpu->context, "IP");
    if (!ip) return -1;

    // Les registres et pools dont vous avez besoin…
    int *zf = (int *)hashmap_get(cpu->context, "ZF");
    int *sf = (int *)hashmap_get(cpu->context, "SF");

    // PUSH
    if (strcmp(m, "PUSH") == 0) {
        int val;
        if (instr->operand1 && instr->operand1[0] != '\0') {
            int *srcp = (int *)resolve_addressing(cpu, instr->operand1);
            if (!srcp) return -1;
            val = *srcp;
        } else {
            int *ax = (int *)hashmap_get(cpu->context, "AX");
            if (!ax) return -1;
            val = *ax;
        }
        return push_value(cpu, val);
    }

    // POP
    if (strcmp(m, "POP") == 0) {
        int result;
        int *destp;
        if (instr->operand1 && instr->operand1[0] != '\0') {
            destp = (int *)resolve_addressing(cpu, instr->operand1);
            if (!destp) return -1;
        } else {
            destp = (int *)hashmap_get(cpu->context, "AX");
            if (!destp) return -1;
        }
        if (pop_value(cpu, &result) < 0) return -1;
        *destp = result;
        return 0;
    }

    // MOV dst, src
    if (strcmp(m, "MOV") == 0) {
        if (!dest || !src) return -1;
        *(int *)dest = *(int *)src;
        return 0;
    }

    // ADD dst, src
    if (strcmp(m, "ADD") == 0) {
        if (!dest || !src) return -1;
        *(int *)dest += *(int *)src;
        return 0;
    }

    // CMP dst, src
    if (strcmp(m, "CMP") == 0) {
        if (!dest || !src) return -1;
        int d = *(int *)dest - *(int *)src;
        int *zf = (int *)hashmap_get(cpu->context, "ZF");
        int *sf = (int *)hashmap_get(cpu->context, "SF");
        if (!zf || !sf) return -1;
        *zf = (d == 0);
        *sf = (d < 0);
        return 0;
    }

     // JMP label
    if (strcmp(m, "JMP") == 0) {
        int addr = atoi(instr->operand1);
        if (!addr) return -1;
        *ip = addr;
        return 0;
    }

    // JZ / JE  label
    if (strcmp(m, "JZ") == 0 || strcmp(m, "JE") == 0) {
        if (!zf) return -1;
        if (*zf) {
            int addr = atoi(instr->operand1);
            if (!addr) return -1;
            *ip = addr;
        }
        return 0;
    }

    // JNZ / JNE label
    if (strcmp(m, "JNZ") == 0 || strcmp(m, "JNE") == 0) {
        if (!zf) return -1;
        if (!*zf) {
            int addr = atoi(instr->operand1);
            if (!addr) return -1;
            *ip = addr;
        }
        return 0;
    }

        // JS label  (jump if SF==1, résultat négatif)
    if (strcmp(m, "JS") == 0) {
        if (!sf) return -1;
        if (*sf) {
            int addr = atoi(instr->operand1);
            if (!addr) return -1;
            *ip = addr;
        }
        return 0;
    }

    // JNS label (jump if SF==0, résultat non négatif)
    if (strcmp(m, "JNS") == 0) {
        if (!sf) return -1;
        if (!*sf) {
            int addr = atoi(instr->operand1);
            if (!addr) return -1;
            *ip = addr;
        }
        return 0;
    }

    // HALT
    if (strcmp(m, "HALT") == 0) {
        Segment *cs = (Segment *)hashmap_get(cpu->memory_handler->allocated, "CS");
        if (!cs) return -1;
        *ip = cs->size;
        return 0;
    }

    // ALLOC / FREE
    if (strcmp(m, "ALLOC") == 0) return alloc_es_segment(cpu);
    if (strcmp(m, "FREE")  == 0) return free_es_segment(cpu);

    // Instruction inconnue
    fprintf(stderr, "[ERREUR] Instruction inconnue : %s\n", m);
    return -1;
}

int execute_instruction(CPU *cpu, Instruction *instr) {
    if (!cpu || !instr || !instr->mnemonic) return -1;

    // Instructions qui n'ont besoin que de operand1 directement (JMP, JZ, etc.)
    if (strcmp(instr->mnemonic, "JMP"  )    == 0 ||
        strcmp(instr->mnemonic, "JZ"   )    == 0 ||
        strcmp(instr->mnemonic, "JNZ"  )    == 0 ||
        strcmp(instr->mnemonic, "JE"   )    == 0 ||
        strcmp(instr->mnemonic, "JNE"  )    == 0 ||
        strcmp(instr->mnemonic, "JS"   )    == 0 ||
        strcmp(instr->mnemonic, "JNS"  )    == 0 ||
        strcmp(instr->mnemonic, "HALT" )    == 0 ||
        strcmp(instr->mnemonic, "PUSH" )    == 0 ||
        strcmp(instr->mnemonic, "POP"  )    == 0 ||
        strcmp(instr->mnemonic, "ALLOC")    == 0 ||
        strcmp(instr->mnemonic, "FREE" )    == 0 ) {
        return handle_instruction(cpu, instr, NULL, NULL);
    }

    void *src = instr->operand2 ? resolve_addressing(cpu, instr->operand2) : NULL;
    void *dest = instr->operand1 ? resolve_addressing(cpu, instr->operand1) : NULL;

    return handle_instruction(cpu, instr, src, dest);
}

// Q6.6 : Récupérer l'instruction suivante
Instruction *fetch_next_instruction(CPU *cpu) {
    if (!cpu) return NULL;

    int *ip = hashmap_get(cpu->context, "IP");
    if (!ip) return NULL;

    Segment *cs = hashmap_get(cpu->memory_handler->allocated, "CS");
    if (!cs) return NULL;

    int index = *ip;
    if (index < 0 || index >= cs->size) return NULL;

    // Charger l'instruction
    Instruction *instr = (Instruction *) load(cpu->memory_handler, "CS", index);

    // Incrémenter IP
    (*ip)++;

    return instr;
}

// Q6.7 : Exécuter le programme

int run_program(CPU *cpu) {
    if (!cpu) return -1;

    printf("=== DÉMARRAGE DU PROGRAMME ===\n");

    // Affichage des registres initiaux
    printf("Registres :\n");
    printf("AX = %d\n", *(int*)hashmap_get(cpu->context, "AX"));
    printf("BX = %d\n", *(int*)hashmap_get(cpu->context, "BX"));
    printf("CX = %d\n", *(int*)hashmap_get(cpu->context, "CX"));
    printf("DX = %d\n", *(int*)hashmap_get(cpu->context, "DX"));

    printf("Exécution :\n[Appuie sur Entrée pour exécuter, 'q' pour quitter]\n");

    while (1) {
        Instruction *instr = fetch_next_instruction(cpu);
        if (!instr) break;

        // Affiche l'instruction courante
        printf("→ %s", instr->mnemonic);
        if (instr->operand1) printf(" %s", instr->operand1);
        if (instr->operand2) printf(", %s", instr->operand2);
        printf("\n");

        // Attente d'une touche utilisateur
        char input = getchar();
        if (input == 'q') break;

        execute_instruction(cpu, instr);
    }

    printf("=== FIN DU PROGRAMME ===\n");

    // Affichage final des registres
    printf("Registres finaux :\n");
    printf("AX = %d\n", *(int*)hashmap_get(cpu->context, "AX"));
    printf("BX = %d\n", *(int*)hashmap_get(cpu->context, "BX"));
    printf("CX = %d\n", *(int*)hashmap_get(cpu->context, "CX"));
    printf("DX = %d\n", *(int*)hashmap_get(cpu->context, "DX"));
    printf("ZF = %d\n", *(int*)hashmap_get(cpu->context, "ZF"));
    printf("SF = %d\n", *(int*)hashmap_get(cpu->context, "SF"));

    return 0;
}

// Exercice 7.2 : push_value
int push_value(CPU *cpu, int value) {
    if (!cpu) return -1;
    int *sp = (int *)hashmap_get(cpu->context, "SP");
    if (!sp) return -1;

    Segment *ss = (Segment *)hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) return -1;

    int addr = *sp - 1;
    if (addr < ss->start) {
        // Stack overflow
        return -1;
    }

    // Allouer et stocker la valeur
    int *p = malloc(sizeof(int));
    if (!p) return -1;
    *p = value;
    store(cpu->memory_handler, "SS", addr - ss->start, p);

    // Mettre à jour SP
    *sp = addr;
    return 0;
}

// Exercice 7.2 : pop_value
int pop_value(CPU *cpu, int *dest) {
    if (!cpu || !dest) return -1;
    int *sp = (int *)hashmap_get(cpu->context, "SP");
    if (!sp) return -1;

    Segment *ss = (Segment *)hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) return -1;

    if (*sp >= ss->start + ss->size) {
        // Stack underflow
        return -1;
    }

    int offset = *sp - ss->start;
    void *cell = load(cpu->memory_handler, "SS", offset);
    if (!cell) return -1;

    int *p = (int *)cell;
    *dest = *p;

    // Libérer la valeur et nettoyer la case
    free(p);
    cpu->memory_handler->memory[ ss->start + offset ] = NULL;

    // Incrémenter SP
    *sp = *sp + 1;
    return 0;
}

// Q8.1
void *segment_override_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    regex_t regex;
    // Regex : \[([A-Z]{2}):([A-Z]{2})\]
    int ret = regcomp(&regex, "^\\[(DS|CS|SS|ES):([A-Z]{2})\\]$", REG_EXTENDED);
    if (ret) return NULL;
    regmatch_t m[3];
    ret = regexec(&regex, operand, 3, m, 0);
    regfree(&regex);
    if (ret != 0) return NULL;
    // Extraire segment
    int len_seg = m[1].rm_eo - m[1].rm_so;
    char segName[3] = {0};
    memcpy(segName, operand + m[1].rm_so, len_seg);
    // Extraire registre
    int len_reg = m[2].rm_eo - m[2].rm_so;
    char regName[3] = {0};
    memcpy(regName, operand + m[2].rm_so, len_reg);
    // Vérifier segment
    Segment *seg = (Segment *)hashmap_get(cpu->memory_handler->allocated, segName);
    if (!seg) return NULL;
    // Récupérer adresse dans registre
    int *regVal = (int *)hashmap_get(cpu->context, regName);
    if (!regVal) return NULL;
    int addr = *regVal;
    if (addr < 0 || addr >= seg->size) return NULL;
    // Charger la valeur
    return load(cpu->memory_handler, segName, addr);
}

int find_free_address_strategy(MemoryHandler *handler, int size, int strategy) {
    if (!handler || size <= 0) return -1;
    Segment *curr = handler->free_list;
    int chosen = -1;
    if (strategy == 0) { // First Fit
        while (curr) {
            if (curr->size >= size) { chosen = curr->start; break; }
            curr = curr->next;
        }
    } else if (strategy == 1) { // Best Fit
        int best_diff = INT_MAX;
        while (curr) {
            if (curr->size >= size) {
                int diff = curr->size - size;
                if (diff < best_diff) { best_diff = diff; chosen = curr->start; }
            }
            curr = curr->next;
        }
    } else if (strategy == 2) { // Worst Fit
        int worst_size = -1;
        while (curr) {
            if (curr->size >= size && curr->size > worst_size) {
                worst_size = curr->size; chosen = curr->start;
            }
            curr = curr->next;
        }
    }
    return chosen;
}

// Q8.2 : Allocation de segment
// Crée un segment ES de taille size à l'adresse trouvée par la stratégie
int alloc_es_segment(CPU *cpu) {
    int *ax = (int *)hashmap_get(cpu->context, "AX");
    int *bx = (int *)hashmap_get(cpu->context, "BX");
    int *zf = (int *)hashmap_get(cpu->context, "ZF");
    int *es = (int *)hashmap_get(cpu->context, "ES");
    if (!ax||!bx||!zf||!es) return -1;
    int size = *ax; int strat = *bx;
    int addr = find_free_address_strategy(cpu->memory_handler, size, strat);
    if (addr<0||create_segment(cpu->memory_handler,"ES",addr,size)<0) { *zf=1; return -1; }
    for(int i=0;i<size;i++){ int *p=malloc(sizeof(int)); *p=0; store(cpu->memory_handler,"ES",i,p); }
    *es = addr; *zf = 0; return 0;
}

int free_es_segment(CPU *cpu) {
    if (!cpu || !cpu->memory_handler) return -1;

    MemoryHandler *h = cpu->memory_handler;
    // 1) Find the ES segment
    Segment *esSeg = (Segment*)hashmap_get(h->allocated, "ES");
    if (!esSeg) return -1;

    // 2) Free each cell and clear its slot
    for (int i = 0; i < esSeg->size; i++) {
        int idx = esSeg->start + i;
        void *p = h->memory[idx];
        if (p) {
            free(p);
            h->memory[idx] = NULL;
        }
    }

    // 3) Remove the segment itself
    remove_segment(h, "ES");

    // 4) Reset the ES register
    int *esReg = (int*)hashmap_get(cpu->context, "ES");
    if (esReg) *esReg = -1;

    return 0;
}


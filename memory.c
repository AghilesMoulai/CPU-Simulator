#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "memory.h"


MemoryHandler *memory_init(int size) {
    MemoryHandler *handler = (MemoryHandler *)malloc(sizeof(MemoryHandler));
    handler->total_size = size;
    handler->memory = (void **)calloc(size,sizeof(void *));

    handler->free_list = (Segment *)malloc(sizeof(Segment));
    handler->free_list->start = 0;
    handler->free_list->size = size;
    handler->free_list->next = NULL;

    handler->allocated = hashmap_create();
    return handler;
}

Segment *find_free_segment(MemoryHandler *handler, int start, int size, Segment **prev) {
    Segment *tmp = handler->free_list;
    *prev = NULL;
    while (tmp) {
        if ((start >= tmp->start) && ((start + size) <= (tmp->start + tmp->size))) {
            return tmp;
        }
        *prev = tmp;
        tmp = tmp->next;
    }
    return NULL;
}

int create_segment(MemoryHandler *handler, const char *name, int start, int size) {
    Segment *prev = NULL;
    Segment *free_seg = find_free_segment(handler, start, size, &prev);

    if (!free_seg) return -1;

    Segment *new_seg = (Segment *)malloc(sizeof(Segment));
    new_seg->start = start;
    new_seg->size = size;
    new_seg->next = NULL;

    hashmap_insert(handler->allocated, name, new_seg);

    if (free_seg->start == start && free_seg->size == size) {
        if (prev) prev->next = free_seg->next;
        else handler->free_list = free_seg->next;
        free(free_seg);
    } else if (free_seg->start == start) {
        free_seg->start += size;
        free_seg->size -= size;
    } else {
        Segment *new_free = (Segment *)malloc(sizeof(Segment));
        if (!new_free) {
            free(new_seg);
            return -1;
        }

        new_free->start = start + size;
        new_free->size = (free_seg->start + free_seg->size) - (start + size);
        new_free->next = free_seg->next;
        free_seg->size = start - free_seg->start;
        free_seg->next = new_free;
    }

    return 1;
}

int remove_segment(MemoryHandler *handler, const char *name) {
    Segment *seg = hashmap_get(handler->allocated, name);
    if (!seg) return -1;

    hashmap_remove(handler->allocated, name);

    Segment *current = handler->free_list, *prev = NULL;

    while (current && current->start < seg->start) {
        prev = current;
        current = current->next;
    }

    if (prev && prev->start + prev->size == seg->start) {
        prev->size += seg->size;
        free(seg);
        seg = prev;
    } else {
        seg->next = current;
        if (prev) prev->next = seg;
        else handler->free_list = seg;
    }

    if (current && seg->start + seg->size == current->start) {
        seg->size += current->size;
        seg->next = current->next;
        free(current);
    }

    return 0;
}

void free_memory(MemoryHandler *handler) {
    if (!handler) return;

    // Determine ES segment bounds to skip
    Segment *esSeg = (Segment*)hashmap_get(handler->allocated, "ES");
    int es_start = -1, es_end = -1;
    if (esSeg) {
        es_start = esSeg->start;
        es_end   = esSeg->start + esSeg->size;
    }

    // Free the content of each memory cell, skipping ES region
    if (handler->memory) {
        for (int i = 0; i < handler->total_size; i++) {
            // Skip cells belonging to ES segment
            if (es_start >= 0 && i >= es_start && i < es_end) continue;
            void *ptr = handler->memory[i];
            if (ptr && ptr != TOMBSTONE) {
                free(ptr);
                handler->memory[i] = NULL;
            }
        }
        free(handler->memory);
    }

    // Free the free_list linked list
    Segment *curr = handler->free_list;
    while (curr) {
        Segment *next = curr->next;
        free(curr);
        curr = next;
    }

    // Free allocated segments (except ES, which was removed by free_es_segment)
    if (handler->allocated) {
        for (int i = 0; i < handler->allocated->size; i++) {
            HashEntry entry = handler->allocated->table[i];
            if (entry.key && entry.key != TOMBSTONE) free(entry.key);
            if (entry.value && entry.value != TOMBSTONE) free(entry.value);
        }
        free(handler->allocated->table);
        free(handler->allocated);
    }

    // Finally free the handler itself
    free(handler);
}




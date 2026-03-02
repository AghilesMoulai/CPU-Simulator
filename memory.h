#ifndef MEMORY2_H
#define MEMORY2_H
#include "hashmap.h"

typedef struct Segment {
    int start;
    int size;
    struct Segment *next;
} Segment;



typedef struct MemoryHandler {
    void **memory;
    int total_size;
    Segment *free_list;
    HashMap *allocated;
} MemoryHandler;


MemoryHandler *memory_init(int size);
Segment *find_free_segment(MemoryHandler *handler, int start, int size, Segment **prev);
int create_segment(MemoryHandler *handler, const char *name, int start, int size);
int remove_segment(MemoryHandler *handler, const char *name);
void free_memory(MemoryHandler *handler);

#endif

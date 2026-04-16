#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include <stddef.h>

typedef int (*comapre_heap_nodes_t)(void* node_1, void* node_2);

typedef struct min_heap_t min_heap_t;

min_heap_t* init_min_heap(comapre_heap_nodes_t compare_nodes);
int push_min_heap(min_heap_t* min_heap, void* node);
void* pop_min_heap(min_heap_t* min_heap);
void* get_min(min_heap_t* min_heap);
size_t get_min_heap_len(min_heap_t* min_heap);
#endif

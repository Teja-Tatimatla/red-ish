#ifndef WAIT_HANDLER_UTILS_H
#define WAIT_HANDLER_UTILS_H

#include "../data_structures/min_heap.h"
#include "../data_structures/linked_list.h"

typedef struct {
  min_heap_t* min_heap;
  linked_list_t* ready_lists;
  size_t ready_lists_len;
} blpop_wait_manager_t;

#endif

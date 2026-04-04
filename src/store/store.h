#ifndef STORE_H
#define STORE_H

#include "../data_manager/hash_map_manager.h"
#include "../data_manager/list_manager.h"

typedef struct store_t {
  map_node_t** hash_map_store;
  linked_list_container_t* list_container;
} store_t;

extern struct store_t store;

#endif

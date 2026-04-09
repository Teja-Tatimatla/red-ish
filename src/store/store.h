#ifndef STORE_H
#define STORE_H

#include "../data_structures/hash_map.h"
#include "../data_structures/list_manager.h"

typedef struct store_t {
  hash_map_container_t* map_container;
  linked_list_container_t* list_container;
} store_t;

extern struct store_t store;

#endif

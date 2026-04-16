#ifndef STORE_H
#define STORE_H

#include "../data_structures/hash_map.h"
#include "../data_structures/linked_list.h"
#include "../cmd_handler/blpop_brpop/blpop_brpop.h"

typedef struct store_t {
  hash_map_container_t* map_container;
  hash_map_container_t* list_container;
  blpop_brpop_wait_manager_t* blpop_wait_manager;
  int epoll_fd;
  int timer_fd;
} store_t;

extern struct store_t store;

#endif

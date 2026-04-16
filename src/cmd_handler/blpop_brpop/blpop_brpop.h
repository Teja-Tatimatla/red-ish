#ifndef BLPOP_RLPOP_WAIT_HANDLER_H
#define BLPOP_RLPOP_WAIT_HANDLER_H

#include "../../connection/connection.h"
#include "../../data_structures/min_heap.h"
#include "../../data_structures/hash_map.h"

typedef struct {
  min_heap_t* min_heap;
  linked_list_t* ready_lists[MAX_WAIT_LIST];
  size_t ready_list_len;
} blpop_brpop_wait_manager_t;

typedef struct {
  connection_t* connection;
  long long deadline_ms;
  uint64_t block_gen;
} blpop_brpop_timer_entry_t;

int compare_nodes_blpop_rlpop_min_heap(void* node_1, void* node_2);
int respond_to_blpop_brpop(connection_t* connection, resp_data_t* resp_data, hash_map_container_t* list_container, int direction);
blpop_brpop_wait_manager_t* init_blpop_wait_manager(const map_operations_t* map_ops);
void destroy_blpop_wait_manager(blpop_brpop_wait_manager_t* blpop_wait_manager);
int arm_blpop_timerfd(void);
#endif

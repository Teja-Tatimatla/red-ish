#ifndef BLPOP_RLPOP_WAIT_HANDLER_H
#define BLPOP_RLPOP_WAIT_HANDLER_H

#include "../../connection/connection.h"

int compare_nodes_blpop_rlpop_min_heap(void* node_1, void* node_2);
int respond_to_blpop_brpop(connection_t* connection, resp_data_t* resp_data, hash_map_container_t* list_container, int direction);
#endif

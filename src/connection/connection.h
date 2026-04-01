#ifndef CONNECTION_H
#define CONNECTION_H

#include "../buffer/buffer.h"
#include "../data_manager/hash_map_manager.h"
#include "../data_manager/list_manager.h"
#include "../data_manager/list_manager.h"
#include "../config.h"

typedef struct resp_data_t resp_data_t;

typedef struct connection_t {
  int connection_fd;
  buffer_t* read_buffer;
  buffer_t* write_buffer;
  resp_data_t* resp_data;
  map_node_t** hash_map_store;
  list_node_t** list_store;
  linked_list_container_t* list_container;
} connection_t;

connection_t* init_connection(int fd);
void destroy_connection(connection_t* connection);

#endif

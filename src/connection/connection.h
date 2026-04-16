#ifndef CONNECTION_H
#define CONNECTION_H

#include <stdint.h>

#include "../config.h"
#include "../buffer/buffer.h"
#include "../data_structures/linked_list.h"
#include "../resp_parser/resp_parser.h"

typedef struct resp_data_t resp_data_t;

typedef struct wait_list_t {
  linked_list_t* list;
  list_node_t* node;
} wait_list_t;

typedef struct {
  int is_blocked;
  int direction;
  wait_list_t* wait_list[MAX_WAIT_LIST];
  size_t wait_list_len;
  uint64_t block_gen;
} connection_state_t;

typedef struct connection_t {
  uint64_t id;
  int connection_fd;
  buffer_t* read_buffer;
  buffer_t* write_buffer;
  resp_data_t* resp_data;
  connection_state_t connection_state;
} connection_t;

connection_t* init_connection(int fd);
void destroy_connection(connection_t* connection);

wait_list_t* init_wait_list(linked_list_t* list, list_node_t* node);

#endif

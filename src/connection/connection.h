#ifndef CONNECTION_H
#define CONNECTION_H

#include <stdint.h>
#include <stdbool.h>

#include "../buffer/buffer.h"
#include "../resp_parser/resp_parser.h"
#include "../data_structures/list_manager.h"
#include "../config.h"

typedef struct resp_data_t resp_data_t;

typedef struct {
  redis_command_e cmd;
  uint8_t* clinet_blocking_resp_req;
  size_t req_len;
  bool is_blocked;
  linked_list_t* blocked_on_lists[MAX_BLOCKED_ON_LISTS];
  size_t list_len;
  long time_out;
} connection_state;

typedef struct connection_t {
  int connection_fd;
  buffer_t* read_buffer;
  buffer_t* write_buffer;
  resp_data_t* resp_data;
  connection_state connection_state;
} connection_t;

connection_t* init_connection(int fd);
void destroy_connection(connection_t* connection);

#endif

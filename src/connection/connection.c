#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <stdatomic.h>

#include "connection.h"
#include "../config.h"
#include "../buffer/buffer.h"
#include "../resp_utils/resp_utils.h"

atomic_uint_fast64_t global_conn_counter = 0;

void destroy_connection_state(connection_state_t* connection_state);

connection_t*
init_connection(int fd) {
  connection_t* connection = calloc(1, sizeof(*connection));
  if(connection == NULL) {
      printf("Failed to allocate memory for connection: %s\n", strerror(errno));
      return NULL;
  }

  connection->connection_fd = fd;
  connection->read_buffer = init_buffer();
  connection->write_buffer = init_buffer();
  connection->resp_data = init_resp_data();

  if(connection->read_buffer == NULL || connection->write_buffer == NULL ||
    connection->resp_data == NULL) {
    printf("Failed to allocate memory for connection structure: %s\n", strerror(errno));
    destroy_connection(connection);
    return NULL;
  }

  return connection;
}

void
destroy_connection(connection_t* connection) {
  if(connection == NULL) {
      return;
  }

  close(connection->connection_fd);
  destroy_buffer(connection->read_buffer);
  destroy_buffer(connection->write_buffer);
  destroy_resp_data(connection->resp_data);
  destroy_connection_state(&connection->connection_state);
  free(connection);

  return;
}

void
destroy_connection_state(connection_state_t* connection_state) {
  if(connection_state == NULL) {
    return;
  }

  for(size_t i = 0; i < MAX_WAIT_LIST; i++) {
    if(connection_state->wait_list[i] != NULL) {
      free(connection_state->wait_list[i]);
    }
  }

  return;
}

wait_list_t*
init_wait_list(linked_list_t* list, list_node_t* node) {
  wait_list_t* wait_list = calloc(1, sizeof(*wait_list));
  if(wait_list == NULL) {
    return NULL;
  }

  wait_list->list = list;
  wait_list->node = node;

  return wait_list;
}

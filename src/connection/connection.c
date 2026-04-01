#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#include "connection.h"
#include "../buffer/buffer.h"
#include "../resp_utils/resp_utils.h"
#include "../data_manager/hash_map_manager.h"
#include "../data_manager/list_manager.h"

connection_t*
init_connection(int fd) {
  connection_t* connection = (connection_t *)malloc(sizeof(*connection));
  if(connection == NULL) {
      printf("Falied to allocate memory for connection: %s\n", strerror(errno));
      return NULL;
  }

  connection->connection_fd = fd;
  connection->read_buffer = init_buffer();
  connection->write_buffer = init_buffer();
  connection->resp_data = init_resp_data();
  connection->hash_map_store = init_hash_map();
  connection->list_container = init_linked_list_container();

  if(connection->read_buffer == NULL || connection->write_buffer == NULL ||
    connection->resp_data == NULL || connection->hash_map_store == NULL ||
    connection->list_container == NULL
  ) {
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
  destroy_hash_map(connection->hash_map_store);
  destroy_linked_list_container(connection->list_container);
  free(connection);

  return;
}

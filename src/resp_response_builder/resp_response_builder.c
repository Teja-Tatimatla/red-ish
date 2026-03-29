#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "resp_response_builder.h"
#include "resp_response_builder_utils.h"
#include "../connection/connection.h"
#include "../data_structures/hash_map.h"

static int respond_to_ping(buffer_t* write_buffer, resp_data_t* resp_data);
static int respond_to_echo(buffer_t* write_buffer, resp_data_t* resp_data);
static int respond_to_set(buffer_t* write_buffer, resp_data_t* resp_data, node_t** store);
static int respond_to_get(buffer_t* write_buffer, resp_data_t* resp_data, node_t** store);
static int respond_to_unknown_cmd(buffer_t* write_buffer);

int
build_resp_response(connection_t* connection) {
  if(connection == NULL || connection->resp_data == NULL) {
    return 0;
  }

  buffer_t* write_buffer = connection->write_buffer;
  resp_data_t* resp_data = connection->resp_data;
  node_t** store = connection->store;

  switch(resp_data->cmd) {
    case REDIS_CMD_PING:
      return respond_to_ping(write_buffer, resp_data);

    case REDIS_CMD_ECHO:
      return respond_to_ping(write_buffer, resp_data);

    case REDIS_CMD_SET:
      return respond_to_set(write_buffer, resp_data, store);

    case REDIS_CMD_GET:
      return respond_to_get(write_buffer, resp_data, store);

    case REDIS_CMD_UNKNOWN:
    default:
      return respond_to_unknown_cmd(write_buffer);
  }

  return 0;
}

int
respond_to_ping(buffer_t* write_buffer, resp_data_t* resp_data) {
  if(resp_data->argc != 1) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'PING'");
    return 1;
  }
  build_simple_string_response(write_buffer, "PONG", 4);
  return 1;
}

int
respond_to_echo(buffer_t* write_buffer, resp_data_t* resp_data) {
  if(resp_data->argc != 2) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'ECHO");
    return 1;
  }
  build_bulk_string_response(write_buffer, resp_data->argv[1], resp_data->argv_len[1]);
  return 1;
}

int
respond_to_set(buffer_t* write_buffer, resp_data_t* resp_data, node_t** store) {
  if(resp_data->argc != 3) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'SET");
    return 1;
  }
  uint8_t* s_key = resp_data->argv[1];
  size_t s_key_len = resp_data->argv_len[1];

  uint8_t* value = resp_data->argv[2];
  size_t value_len = resp_data->argv_len[2];
  if(set_store((char *)s_key, s_key_len, (char *)value, value_len, store) == 0) {
    build_error_response(write_buffer, "ERR could not set key");
    return 1;
  }
  build_simple_string_response(write_buffer, "OK", 2);
  return 1;
}

int
respond_to_get(buffer_t* write_buffer, resp_data_t* resp_data, node_t** store) {
  if(resp_data->argc != 2) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'GET");
    return 1;
  }
  node_t* node;
  uint8_t* g_key = resp_data->argv[1];
  size_t g_key_len = resp_data->argv_len[1];
  if((node = get_store((char *)g_key, g_key_len, store)) == NULL) {
    build_null_bulk_string(write_buffer);
    return 1;
  }
  build_bulk_string_response(write_buffer, (uint8_t *)node->value, node->value_len);
  return 1;
}

int
respond_to_unknown_cmd(buffer_t* write_buffer) {
  build_error_response(write_buffer, "ERR unknown command");
  return 1;
}

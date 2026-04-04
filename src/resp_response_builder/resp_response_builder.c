//TODO: check build_response return before proceeding
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "resp_response_builder.h"
#include "resp_response_builder_utils.h"
#include "../connection/connection.h"
#include "../store/store.h"
#include "../data_manager/hash_map_manager.h"
#include "../data_manager/list_manager.h"


static int
respond_to_ping(buffer_t* write_buffer, resp_data_t* resp_data) {
  if(resp_data->argc != 1) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'PING'");
    return 1;
  }
  build_simple_string_response(write_buffer, "PONG", 4);
  return 1;
}

static int
respond_to_echo(buffer_t* write_buffer, resp_data_t* resp_data) {
  if(resp_data->argc != 2) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'ECHO'");
    return 1;
  }
  build_bulk_string_response(write_buffer, resp_data->argv[1], resp_data->argv_len[1]);
  return 1;
}

static int
respond_to_set(buffer_t* write_buffer, resp_data_t* resp_data, map_node_t** store) {
  if(resp_data->argc != 3 && resp_data->argc != 5) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'SET'");
    return 1;
  }
  /*
   * set_store return -1 when malloc fails.
   * it return 0 when set has invalid options.
   * it returns 1 on success.
   */
  int set_store_status = set_map(resp_data, store);
  if(set_store_status == -1) {
    build_error_response(write_buffer, "ERR could not set key");
    return 1;
  } else if(set_store_status == 0) {
    build_error_response(write_buffer, "ERR invalid additional arguments for 'SET'");
    return 1;
  }

  build_simple_string_response(write_buffer, "OK", 2);
  return 1;
}

static int
respond_to_get(buffer_t* write_buffer, resp_data_t* resp_data, map_node_t** store) {
  if(resp_data->argc != 2) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'GET'");
    return 1;
  }

  map_node_t* node;
  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];
  if((node = get_map((char *)key, key_len, store)) == NULL) {
    build_null_bulk_string_response(write_buffer);
    return 1;
  }

  build_bulk_string_response(write_buffer, (uint8_t *)node->value, node->value_len);
  return 1;
}

static int
respond_to_rpush_lpush(buffer_t* write_buffer, linked_list_container_t* list_container, resp_data_t* resp_data, int append) {
  if(resp_data->argc < 3) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'RPUSH'");
    return 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  uint8_t* value = resp_data->argv[2];
  size_t value_len = resp_data->argv_len[2];

  linked_list_t* linked_list = add_element(list_container, (char *)key, key_len, (char *)value, value_len, append);
  if(linked_list == NULL) {
    build_error_response(write_buffer, "ERR failed to add element(s) to list via 'RPUSH'");
    return 1;
  }

  // Once we have the linked list via add_elemnt, we can directly append values
  // without needing to find the list in the lists array
  if(resp_data->argc >= 4) {
    for(size_t i = 3; i < resp_data->argc; i++) {
      uint8_t* value = resp_data->argv[i];
      size_t value_len = resp_data->argv_len[i];

      int add_element_to_list_status = add_element_to_list(linked_list, (char *)value, value_len, append);
      if(add_element_to_list_status == 0) {
        build_error_response(write_buffer, "ERR failed to add element(s) to list via 'RPUSH'");
        return 1;
      }
    }
  }

  build_integer_response(write_buffer, linked_list->length);
  return 1;
}

static int
respond_to_lrange(buffer_t* write_buffer, resp_data_t* resp_data, linked_list_container_t* list_container) {
  if(resp_data->argc != 4) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'LRANGE'");
    return 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];


  char* start_index_string_copy = strndup((char *)resp_data->argv[2], resp_data->argv_len[2]);
  if(start_index_string_copy == NULL) {
    build_error_response(write_buffer, "ERR 'LRANGE' failed");
    return 1;
  }
  long start_index_long = strtol(start_index_string_copy, NULL, 10);
  int start_index = (int)start_index_long;


  char* end_index_string_copy = strndup((char *)resp_data->argv[3], resp_data->argv_len[3]);
  if(end_index_string_copy == NULL) {
    build_error_response(write_buffer, "ERR 'LRANGE' failed");
    return 1;
  }
  long end_index_long = strtol(end_index_string_copy, NULL, 10);
  int end_index = (int)end_index_long;


  size_t span;
  list_node_t* node = get_list_elements(list_container, (char *)key, key_len, start_index, end_index, &span);
  if(node == NULL) {
    build_empty_array(write_buffer);
    return 1;
  }


  if(build_array_response_for_lrange(write_buffer, node, span) == 0) {
    build_error_response(write_buffer, "ERR 'LRANGE' failed");
    return 1;
  }

  return 1;

}

static int
respond_to_llen(buffer_t* write_buffer, resp_data_t* resp_data, linked_list_container_t* list_container) {
  if(resp_data->argc != 2) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'LLEN'");
    return 1;
  }

  linked_list_t** linked_lists = list_container->linked_lists;
  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  linked_list_t* linked_list = NULL;
  for(size_t i = 0; i < list_container->length; i++) {
    if(key_len == linked_lists[i]->key_len && strncmp(linked_lists[i]->key, (char *)key, key_len) == 0) {
      linked_list = linked_lists[i];
      break;
    }
  }

  if(linked_list == NULL) {
    build_integer_response(write_buffer, 0);
    return 1;
  }

  build_integer_response(write_buffer, linked_list->length);
  return 1;
}

static int
respond_to_lpop(buffer_t* write_buffer, resp_data_t* resp_data, linked_list_container_t* list_container) {
  if(resp_data->argc < 2 || resp_data->argc > 3) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'LPOP'");
    return 1;
  }

  linked_list_t** linked_lists = list_container->linked_lists;
  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  linked_list_t* linked_list = NULL;
  for(size_t i = 0; i < list_container->length; i++) {
    if(linked_lists[i]->key_len == key_len && strncmp(linked_lists[i]->key, (char *)key, key_len) == 0) {
      linked_list =  linked_lists[i];
      break;
    }
  }

  if(resp_data->argc == 2) {
    list_node_t* head = linked_list->head;
    if(head == NULL) {
      build_null_bulk_string_response(write_buffer);
      return 1;
    }

    if(head->next != NULL) {
     linked_list->head = head->next;
     linked_list->head->prev = NULL;
     linked_list->length -= 1;

     if(build_bulk_string_response(write_buffer, (uint8_t *)head->value, head->value_len) != 1) {
       build_error_response(write_buffer, "ERR 'LPOP' failed");
       destroy_list_node(head);
       return 1;
     }

     destroy_list_node(head);
     return 1;
    }

    linked_list->head = NULL;
    linked_list->tail = NULL;
    linked_list->length = 0;

    if(build_bulk_string_response(write_buffer, (uint8_t *)head->value, head->value_len) != 1) {
      build_error_response(write_buffer, "ERR 'LPOP' failed");
      destroy_list_node(head);
      return 1;
    }

    destroy_list_node(head);
    return 1;
  }

  if(resp_data->argc == 3) {
    char* str_num_elements_pop = strndup((char *)resp_data->argv[2], resp_data->argv_len[2]);
    long long_num_elements_pop = strtol(str_num_elements_pop, NULL, 10);
    int int_num_elements_pop = (int)long_num_elements_pop;

    if(int_num_elements_pop == 0) {
      build_empty_array(write_buffer);
      return 1;
    }

    if(build_array_response_for_lpop(write_buffer, linked_list, int_num_elements_pop) != 1) {
      build_error_response(write_buffer, "ERR 'LPOP' failed");
      return 1;
    }
  }

  return 1;
}

static int
respond_to_unknown_cmd(buffer_t* write_buffer) {
  build_error_response(write_buffer, "ERR unknown command");
  return 1;
}


int
build_resp_response(connection_t* connection) {
  if(connection == NULL || connection->resp_data == NULL) {
    return 0;
  }

  buffer_t* write_buffer = connection->write_buffer;
  resp_data_t* resp_data = connection->resp_data;
  map_node_t** hash_map = store.hash_map_store;
  linked_list_container_t* list_container = store.list_container;

  switch(resp_data->cmd) {
    case REDIS_CMD_PING:
      return respond_to_ping(write_buffer, resp_data);

    case REDIS_CMD_ECHO:
      return respond_to_echo(write_buffer, resp_data);

    case REDIS_CMD_SET:
      return respond_to_set(write_buffer, resp_data, hash_map);

    case REDIS_CMD_GET:
      return respond_to_get(write_buffer, resp_data, hash_map);

    case REDIS_CMD_RPUSH:
      return respond_to_rpush_lpush(write_buffer, list_container, resp_data, 1);

    case REDIS_CMD_LPUSH:
      return respond_to_rpush_lpush(write_buffer, list_container, resp_data, 0);

    case REDIS_CMD_LRANGE:
      return respond_to_lrange(write_buffer, resp_data, list_container);

    case REDIS_CMD_LLEN:
      return respond_to_llen(write_buffer, resp_data, list_container);

    case REDIS_CMD_LPOP:
      return respond_to_lpop(write_buffer, resp_data, list_container);

    case REDIS_CMD_UNKNOWN:
    default:
      return respond_to_unknown_cmd(write_buffer);
  }

  return 0;
}

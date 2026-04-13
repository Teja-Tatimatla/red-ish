#include "blpop_brpop.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"
#include <stddef.h>
#include <string.h>

static int blpop_brpop_res_helper(buffer_t* write_buffer, linked_list_t* list, char* value, size_t value_len, int direction);

int
compare_nodes_blpop_min_heap(void* node_1, void* node_2) {
  if(node_1 == NULL || node_2 == NULL) {
    return -1;
  }

  connection_t* n_1 = (connection_t*)node_1;
  connection_t* n_2 = (connection_t*)node_2;

  if(n_1->connection_state.timer >= n_2->connection_state.timer) {
    return 1;
  }

  return 0;
}

int
respond_to_blpop_brpop(connection_t* connection, resp_data_t* resp_data, hash_map_container_t* list_container, int direction) {
  if(resp_data->argc < 3) {
    build_error_response(connection->write_buffer, "ERR incorrect number of arguments for 'BLPOP'");
    return 1;
  }

  linked_list_t* wait_list[resp_data->argc - 2];
  size_t wait_list_len = 0;

  uint8_t* list_key;
  size_t list_key_len;

  for(size_t i = 1; i < resp_data->argc; i++) {
    list_key = resp_data->argv[i];
    list_key_len = resp_data->argv_len[i];

    map_node_t* node = get_map(list_container, list_key, list_key_len);
    if(node == NULL) {
      linked_list_t* list = init_linked_list((char *)list_key, list_key_len);
      if(list == NULL) {
        build_error_response(connection->write_buffer, "ERR BLPOP failed");
        return 1;
      }
      if(set_map(list_container, list_key, list_key_len, list, sizeof(*list), LINKED_LIST) == -1) {
        build_error_response(connection->write_buffer, "ERR BLPOP failed");
        return 1;
      }
      wait_list[wait_list_len] = list;
      wait_list_len++;
      continue;
    }

    linked_list_t* list = (linked_list_t *)node->value;
    if(list->length == 0) {
      wait_list[wait_list_len] = list;
      wait_list_len++;
      continue;
    }

    if(direction == 1) {
      size_t popped_val_len = list->tail->value_len;
      char popped_val[popped_val_len];
      memcpy(popped_val, list->tail->value, popped_val_len);
      return blpop_brpop_res_helper(connection->write_buffer, list, popped_val, popped_val_len, direction);
    }

    size_t popped_val_len = list->head->value_len;
    char popped_val[popped_val_len];
    memcpy(popped_val, list->head->value, popped_val_len);
    return blpop_brpop_res_helper(connection->write_buffer, list, popped_val, popped_val_len, direction);
  }

  // Handle wait list
  if(wait_list_len > 0) {
    connection->connection_state.is_blocked = 1;
    for(size_t i = 0; i < wait_list_len; i++) {
      if(add_element(connection->connection_state.waiting_on_list, wait_list[i]->key, wait_list[i]->length, 1, 0) == 0) {
        return 0;
      }

      // ************************* Continue Here after making linked_list generic *************************
      if(add_element(wait_list[i]->client_wait_list, connection, 0, 1, 1)) {

      }

    }
  }

  return 1;
}

static int
blpop_brpop_res_helper(buffer_t* write_buffer, linked_list_t* list, char* value, size_t value_len, int direction) {
  if(list == NULL || value == NULL || write_buffer == NULL) {
    return 0;
  }

  if(pop_elements_from_list(list, 1, direction) == 0) {
    build_error_response(write_buffer, "ERR BLPOP failed");
    return 1;
  }

  if(build_array_response_for_blpop_brpop(write_buffer, list->key, list->key_len, value, value_len) == 0) {
    return 0;
  }

  return 1;
}

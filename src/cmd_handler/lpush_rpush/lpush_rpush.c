#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "../../store/store.h"
#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../wait_handler/wait_handler.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"

int
respond_to_rpush_lpush(buffer_t* write_buffer, hash_map_container_t* list_container, resp_data_t* resp_data, int append) {
  if(resp_data->argc < 3) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'LPUSH/RPUSH'");
    return 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  uint8_t* value = resp_data->argv[2];
  size_t value_len = resp_data->argv_len[2];

  /*
   * map_node_t*->value is linked_list_t*
  */
  map_node_t* list_node = get_map(list_container, key, key_len);

  linked_list_t* linked_list = NULL;
  if(list_node == NULL || list_node->value == NULL) {
    linked_list = init_linked_list((char *)key, key_len);
    if(linked_list == NULL) {
      build_error_response(write_buffer, "ERR failed to add element(s) to list via 'LPUSH/RPUSH'");
      return 1;
    }
    if(set_map(list_container, key, key_len, linked_list, sizeof(*linked_list), LINKED_LIST) == 0) {
      destroy_linked_list(linked_list);
      build_error_response(write_buffer, "ERR failed to add element(s) to list via 'LPUSH/RPUSH'");
      return 1;
    }
  } else {
    linked_list = (linked_list_t *)list_node->value;
  }

  for(size_t i = 2; i < resp_data->argc; i++) {
    uint8_t* value = (uint8_t *)(resp_data->argv)[i];
    size_t value_len = resp_data->argv_len[i];

    if(add_element(linked_list, (char *)value, value_len, append, 0) == NULL) {
      build_error_response(write_buffer, "ERR failed to add element(s) to list via 'LPUSH/RPUSH'");
      return 1;
    }
  }

  /*
   * We capture the list length in list_len because,
   * if client is waiting on this list (client_wait_list->length > 0)
   * blpop_brpop_timeout_check_0() will pop the element from the list.
   * if we run build_integer_response(write_buffer, linked_list->length);
   * we'll report the length will have been modified(len -1 now) because - pointers.
   */
  size_t list_len = linked_list->length;
  build_integer_response(write_buffer, list_len);


  if(linked_list->client_wait_list->length > 0) {
    store.blpop_wait_manager->ready_lists[store.blpop_wait_manager->ready_list_len] = linked_list;
    store.blpop_wait_manager->ready_list_len++;
    blpop_brpop_timeout_check_0();
  }

  return 1;
}


void
free_list_value(void* value, size_t value_len, value_structure_e value_structure) {
  (void)value_structure;

  if(value == NULL) {
    return;
  }

  linked_list_t* linked_list = (linked_list_t *)value;
  destroy_linked_list(linked_list);
}

void*
return_list_value(void* value, size_t value_len, value_structure_e value_struct) {
  (void)value_struct;

  return value;
}

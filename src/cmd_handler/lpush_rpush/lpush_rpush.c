#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"
#include <stddef.h>
#include <stdio.h>

// Bloated - rewrite this function
int
respond_to_rpush_lpush(buffer_t* write_buffer, hash_map_container_t* list_container, resp_data_t* resp_data, int append) {
  if(resp_data->argc < 3) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'RPUSH'");
    return 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  uint8_t* value = resp_data->argv[2];
  size_t value_len = resp_data->argv_len[2];

  // map_node_t*->value is linked_list_t*
  map_node_t* list_node = get_map(list_container, key, key_len);
  //printf("%zu\n", list_node->value_len);

  linked_list_t* linked_list = NULL;
  if(list_node == NULL || list_node->value == NULL) {
    linked_list = add_element(NULL, (char *)value, value_len, append);
    printf("First %zu\n", linked_list->head->value_len);
    if(linked_list == NULL) {
      build_error_response(write_buffer, "ERR failed to add element(s) to list via 'RPUSH'");
      return 1;
    }
    if(set_map(list_container, key, key_len, linked_list, sizeof(*linked_list), LINKED_LIST) == 0) {
      destroy_linked_list(linked_list);
      build_error_response(write_buffer, "ERR failed to add element(s) to list via 'RPUSH'");
      return 1;
    }
    printf("Second %zu\n", list_container->length);
  } else {
    linked_list = (linked_list_t *)list_node->value;
    if(add_element_to_list(linked_list, (char *)value, value_len, append) == 0) {
      build_error_response(write_buffer, "ERR failed to add element(s)");
      return 1;
    }
    printf("special %s\n", (char *)linked_list->head->value);
  }

  // Once we have the linked list via add_elemnt, we can directly append values
  // to the list without worrying about head/tail
  if(resp_data->argc >= 4) {
    for(size_t i = 3; i < resp_data->argc; i++) {
      uint8_t* value = resp_data->argv[i];
      size_t value_len = resp_data->argv_len[i];

      int add_element_to_list_status = add_element_to_list(linked_list, (char *)value, value_len, append);
      if(add_element_to_list_status == 0) {
        build_error_response(write_buffer, "ERR failed to add element(s) to list via 'RPUSH'");
        return 1;
      }
      printf("Third %zu\n", list_container->length);
    }
  }

  printf("Fourth %zu\n", linked_list->length);
  build_integer_response(write_buffer, linked_list->length);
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

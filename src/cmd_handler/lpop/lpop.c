// TODO: Move the list popping logic to linked_list.c
#include <string.h>
#include <stdlib.h>

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"

int
respond_to_lpop(buffer_t* write_buffer, resp_data_t* resp_data, hash_map_container_t* list_container) {
  if(resp_data->argc < 2 || resp_data->argc > 3) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'LPOP'");
    return 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  map_node_t* node = get_map(list_container, key, key_len);
  if(node == NULL || node->value == NULL) {
    build_null_bulk_string_response(write_buffer);
    return 1;
  }

  linked_list_t* linked_list = (linked_list_t *)node->value;
  if(resp_data->argc == 2) {
    if(build_bulk_string_response(write_buffer, linked_list->head->value, linked_list->head->value_len) != 1) {
      build_error_response(write_buffer, "ERR 'LPOP' failed");
      return 1;
    }
    if(pop_elements_from_list(linked_list, 1, 0) == 0) {
      build_error_response(write_buffer, "ERR 'LPOP' failed");
      return 1;
    }
  }

  if(resp_data->argc == 3) {
    char* str_num_elements_pop = strndup((char *)resp_data->argv[2], resp_data->argv_len[2]);
    long long_num_elements_pop = strtol(str_num_elements_pop, NULL, 10);
    int int_num_elements_pop = (int)long_num_elements_pop;

    if(int_num_elements_pop > linked_list->length) {
      int_num_elements_pop = linked_list->length;
    }

    if(int_num_elements_pop == 0) {
      build_empty_array(write_buffer);
      free(str_num_elements_pop);
      return 1;
    }

    if(build_array_response_for_lpop(write_buffer, linked_list, int_num_elements_pop) != 1) {
      build_error_response(write_buffer, "ERR 'LPOP' failed");
      free(str_num_elements_pop);
      return 1;
    }

    free(str_num_elements_pop);
  }

  return 1;
}

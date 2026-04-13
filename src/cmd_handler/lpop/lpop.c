// TODO: Move the list popping logic to linked_list.c
#include <string.h>
#include <stdlib.h>

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_utils/resp_utils.h"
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
    uint8_t* span_bytes = resp_data->argv[2];
    size_t span_bytes_len = resp_data->argv_len[2];
    int span;

    if(parse_int_bytes(span_bytes, span_bytes_len, &span) == -1) {
      build_error_response(write_buffer, "ERR 'LPOP' failed");
      return 1;
    }

    if(span > linked_list->length) {
      span = linked_list->length;
    }

    if(span == 0) {
      build_empty_array(write_buffer);
      return 1;
    }

    if(build_array_response_for_lpop(write_buffer, linked_list, span) != 1) {
      build_error_response(write_buffer, "ERR 'LPOP' failed");
      return 1;
    }

  }

  return 1;
}

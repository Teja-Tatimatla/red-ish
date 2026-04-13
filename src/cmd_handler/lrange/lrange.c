#include <string.h>
#include <stdlib.h>

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_utils/resp_utils.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"

int
respond_to_lrange(buffer_t* write_buffer, resp_data_t* resp_data, hash_map_container_t* list_container) {
  if(resp_data->argc != 4) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'LRANGE'");
    return 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  uint8_t* start_index_bytes = resp_data->argv[2];
  size_t start_index_bytes_len = resp_data->argv_len[2];
  int start_index;

  if(parse_int_bytes(start_index_bytes, start_index_bytes_len, &start_index) == -1) {
    build_error_response(write_buffer, "ERR 'LRANGE' failed");
    return 1;
  }

  uint8_t* end_index_bytes = resp_data->argv[3];
  size_t end_index_bytes_len = resp_data->argv_len[3];
  int end_index;

  if(parse_int_bytes(end_index_bytes, end_index_bytes_len, &end_index) == -1) {
    build_error_response(write_buffer, "ERR 'LRANGE' failed");
    return 1;
  }

  size_t span;
  map_node_t* node = get_map(list_container, key, key_len);
  if(node == NULL || node->value == NULL) {
    build_empty_array(write_buffer);
    return 1;
  }

  linked_list_t* linked_list = (linked_list_t *)node->value;
  list_node_t* list_node = get_list_elements(linked_list, (char *)key, key_len, start_index, end_index, &span);

  if (linked_list->length == 0 || list_node == NULL) {
    build_empty_array(write_buffer);
    return 1;
  }

  if(build_array_response_for_lrange(write_buffer, list_node, span) == 0) {
    build_error_response(write_buffer, "ERR 'LRANGE' failed");
    return 1;
  }

  return 1;
}

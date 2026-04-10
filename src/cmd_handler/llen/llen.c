#include <string.h>

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"


int
respond_to_llen(buffer_t* write_buffer, resp_data_t* resp_data, hash_map_container_t* list_container) {
  if(resp_data->argc != 2) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'LLEN'");
    return 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  map_node_t* node = get_map(list_container, key, key_len);
  if(node == NULL || node->value == NULL) {
    build_integer_response(write_buffer, 0);
    return 1;
  }

  linked_list_t* linked_list = (linked_list_t*)node->value;

  build_integer_response(write_buffer, linked_list->length);
  return 1;
}

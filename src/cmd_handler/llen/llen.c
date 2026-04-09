#include <string.h>

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"


int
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

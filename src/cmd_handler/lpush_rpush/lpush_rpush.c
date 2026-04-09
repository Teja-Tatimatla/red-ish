#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"

int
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

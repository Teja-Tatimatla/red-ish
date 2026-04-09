#include <string.h>
#include <stdlib.h>

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"

int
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

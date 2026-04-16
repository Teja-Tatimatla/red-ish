#ifndef RESP_RESPONSE_BUILDER_UTILS_H
#define RESP_RESPONSE_BUILDER_UTILS_H

#include "../buffer/buffer.h"
#include "../data_structures/linked_list.h"

void build_error_response(buffer_t* write_buffer, char* err_txt);
void build_simple_string_response(buffer_t* write_buffer, char* text, size_t text_len);
int build_bulk_string_response(buffer_t* write_buffer, uint8_t* text, size_t text_len);
int build_integer_response(buffer_t* write_buffer, int integer);
int build_empty_array(buffer_t* write_buffer);
int build_null_bulk_string_response(buffer_t* write_buffer);
int build_null_array(buffer_t* write_buffer);

int build_array_response_for_lrange(buffer_t* write_buffer, list_node_t* node, size_t span);
int build_array_response_for_lpop(buffer_t* write_buffer, linked_list_t* linked_list, int elements_to_remove);
int build_array_response_for_blpop_brpop(buffer_t* write_buffer, char* list_key, size_t list_key_len, char* popped_val, size_t popped_val_len);
#endif

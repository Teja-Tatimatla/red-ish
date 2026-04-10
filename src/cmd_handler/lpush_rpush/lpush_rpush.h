#ifndef CMD_LPUSH_RPUSH_H
#define CMD_LPUSH_RPUSH_H

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../data_structures/linked_list.h"

int respond_to_rpush_lpush(buffer_t* write_buffer, hash_map_container_t* list_container, resp_data_t* resp_data, int append);
void free_list_value(void* value, size_t value_len, value_structure_e value_structure);
void* return_list_value(void* value, size_t value_len, value_structure_e value_struct);
#endif

#ifndef CMD_LRANGE_H
#define CMD_LRANGE_H

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../data_structures/linked_list.h"

int respond_to_lrange(buffer_t* write_buffer, resp_data_t* resp_data, hash_map_container_t* list_container);

#endif

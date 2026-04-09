#ifndef CMD_LRANGE_H
#define CMD_LRANGE_H

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../data_structures/list_manager.h"

int respond_to_lrange(buffer_t* write_buffer, resp_data_t* resp_data, linked_list_container_t* list_container);

#endif

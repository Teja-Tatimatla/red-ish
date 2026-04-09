#ifndef CMD_LPUSH_RPUSH_H
#define CMD_LPUSH_RPUSH_H

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../data_structures/list_manager.h"

int respond_to_rpush_lpush(buffer_t* write_buffer, linked_list_container_t* list_container, resp_data_t* resp_data, int append);

#endif

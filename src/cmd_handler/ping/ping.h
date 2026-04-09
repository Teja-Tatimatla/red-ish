#ifndef CMD_PING_H
#define CMD_PING_H

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"

int respond_to_ping(buffer_t* write_buffer, resp_data_t* resp_data);

#endif

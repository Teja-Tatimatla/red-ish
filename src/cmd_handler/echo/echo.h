#ifndef CMD_ECHO_H
#define CMD_ECHO_H

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"

int respond_to_echo(buffer_t* write_buffer, resp_data_t* resp_data);

#endif

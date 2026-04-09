#ifndef CMD_UNKNOWN_H
#define CMD_UNKNOWN_H

#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../data_structures/hash_map.h"

int respond_to_unknown_cmd(buffer_t* write_buffer);

#endif

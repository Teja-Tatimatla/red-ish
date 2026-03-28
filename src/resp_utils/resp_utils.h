#ifndef RESP_UTILS_H
#define RESP_UTILS_H

#include "../resp_parser/resp_parser.h"

resp_data_t* init_resp_data();
void destroy_resp_data(resp_data_t* resp_data);
int find_crlf_index(uint8_t* buffer, size_t buffer_len, size_t* header_crlf_index);
int parse_int_bytes(uint8_t* buffer, size_t text_len, int* number_of_args);
redis_command_e lookup_redis_command(uint8_t* argv0, size_t argv0_len);
#endif

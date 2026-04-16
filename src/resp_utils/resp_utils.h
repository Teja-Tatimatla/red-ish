#ifndef RESP_UTILS_H
#define RESP_UTILS_H

#include "../resp_parser/resp_parser.h"

typedef struct {
  const char *cmd_text;
  redis_command_e cmd_enum;
} redis_command_mapping_t;

resp_data_t* init_resp_data();
void destroy_resp_data(resp_data_t* resp_data);
int find_crlf_index(uint8_t* buffer, size_t buffer_len, size_t* header_crlf_index);
int parse_int_bytes(uint8_t* buffer, size_t text_len, int* number_of_args);
int parse_timeout_ms_bytes(const uint8_t* buffer, size_t text_len, long long* out_ms);
redis_command_e lookup_redis_command(uint8_t* argv0, size_t argv0_len);
redis_cmd_set_options_e lookup_set_option(uint8_t* argv_i, size_t argv_i_len);
long long get_time_ms();
long get_time_sec();

#endif

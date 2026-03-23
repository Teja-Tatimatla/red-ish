#ifndef RESP_PARSER_H
#define RESP_PARSER_H

#include <stddef.h>
#include <stdint.h>
#include "../config.h"

typedef enum {
  RESP_SIMPLE_STRING = '+',
  RESP_ERROR = '-',
  RESP_INTEGER = ':',
  RESP_BULK_STRING = '$',
  RESP_ARRAY = '*'
} resp_e;

typedef enum {
  REDIS_CMD_UNKNOWN,
  REDIS_CMD_PING,
  REDIS_CMD_ECHO
} redis_command_e;

typedef struct {
  redis_command_e cmd;
  size_t argc;
  uint8_t* argv[MAX_RESP_ARGUMENTS];
  size_t argv_len[MAX_RESP_ARGUMENTS];
  size_t cursor;
} parsed_resp_data_t;

int parse_resp_request(uint8_t* buffer, size_t buffer_len, parsed_resp_data_t* resp_data);
int parse_bulk_strings(uint8_t* buffer, size_t buffer_len, parsed_resp_data_t* resp_data, size_t index);
#endif

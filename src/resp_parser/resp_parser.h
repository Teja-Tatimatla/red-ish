#ifndef RESP_PARSER_H
#define RESP_PARSER_H

#include <stddef.h>
#include <stdint.h>

#include "../config.h"
#include "../cmd_handler/set_get/set_get.h"

/*  Forward declaration */
typedef struct connection_t connection_t;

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
  REDIS_CMD_ECHO,
  REDIS_CMD_SET,
  REDIS_CMD_GET,
  REDIS_CMD_RPUSH,
  REDIS_CMD_LPUSH,
  REDIS_CMD_LRANGE,
  REDIS_CMD_LLEN,
  REDIS_CMD_LPOP,
  REDIS_CMD_BLPOP,
  REDIS_CMD_BRPOP
} redis_command_e;

/*
typedef enum {
  UNKONWN_OPTION,
  NONE,
  SET_PX,
  SET_EX
} redis_cmd_set_options_e;
*/

typedef struct resp_data_t {
  redis_command_e cmd;
  size_t argc;
  uint8_t* argv[MAX_RESP_ARGUMENTS];
  size_t argv_len[MAX_RESP_ARGUMENTS];
  size_t cursor;
} resp_data_t;

int parse_resp_request(connection_t* connection);
int parse_bulk_strings(uint8_t* buffer, size_t buffer_len, resp_data_t* resp_data, size_t index);
#endif

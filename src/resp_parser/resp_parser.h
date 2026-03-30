#ifndef RESP_PARSER_H
#define RESP_PARSER_H

#include <stddef.h>
#include <stdint.h>

#include "../config.h"

typedef struct connection_t connection_t;
/*  Forward declaration
 * When we have circular includes the compiler gets
 * stuck in an infinite loop even with header guards as
 * it can't figure out when file to include first.
 * In these case we use Forward declaration.
 * In connection.h we have declaration typedef struct connection_t {.....} connection_t;
 * Why this happens
 * The "Tag" Issue: In C, struct MyStruct and the typedef MyStruct are technically different things.
 * The Missing Link: If you just say typedef struct resp_data_t resp_data_t;, the compiler says: "Okay, I'll remember that name."
 * The Conflict: If you use an "anonymous" struct (one without a name after the word struct), you cannot forward declare it effectively because there is no "tag" for the compiler to refer back to later.
  */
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
  REDIS_CMD_GET
} redis_command_e;

typedef enum {
  UNKONWN_OPTION,
  NONE,
  SET_PX,
  SET_EX
} redis_cmd_set_options_e;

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

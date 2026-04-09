#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <time.h>
#include <sys/types.h>

#include "resp_utils.h"
#include "../cmd_handler/set_get/set_get.h"

static int command_equals(uint8_t* command_text, size_t command_len, char* expected_text);
static uint8_t ascii_to_upper(uint8_t ch);

static const redis_command_mapping_t command_table[] = {
  {"PING",    REDIS_CMD_PING},
  {"ECHO",    REDIS_CMD_ECHO},
  {"GET",     REDIS_CMD_GET},
  {"SET",     REDIS_CMD_SET},
  {"RPUSH",   REDIS_CMD_RPUSH},
  {"LPUSH",   REDIS_CMD_LPUSH},
  {"LRANGE",  REDIS_CMD_LRANGE},
  {"LLEN",    REDIS_CMD_LLEN},
  {"LPOP",    REDIS_CMD_LPOP}
};

#define COMMANDS_TOTAL (sizeof(command_table)/sizeof(command_table[0]))

resp_data_t*
init_resp_data() {
  resp_data_t* parsed_data = (resp_data_t *)malloc(sizeof(*parsed_data));
  if(parsed_data == NULL) {
    return NULL;
  }

  parsed_data->cmd = REDIS_CMD_UNKNOWN;
  parsed_data->argc = 0;
  parsed_data->cursor = 0;

  for(size_t i = 0; i < MAX_RESP_ARGUMENTS; i++) {
    parsed_data->argv[i] = NULL;
    parsed_data->argv_len[i] = 0;
  }

  return parsed_data;
}

void
destroy_resp_data(resp_data_t* parsed_data) {
  if(parsed_data == NULL) {
    return;
  }

  for(size_t i = 0; i < parsed_data->argc; i++) {
    if(parsed_data->argv[i] != NULL) {
      free(parsed_data->argv[i]);
      parsed_data->argv[i] = NULL;
    }
  }

  free(parsed_data);
  return;
}

int
find_crlf_index(uint8_t* buffer, size_t buffer_len, size_t *header_crlf_index) {
  if(!buffer || buffer_len < 2 || !header_crlf_index) {
    return -1;
  }

  for(size_t i = 0; i + 1 < buffer_len; i++) {
    if(buffer[i] == '\r' && buffer[i + 1] == '\n') {
      *header_crlf_index = i;
      return 0;
    }
  }

  return -1;
}

int
parse_int_bytes(uint8_t *buffer, size_t text_len, int *out_value) {
  if (!buffer || text_len == 0 || !out_value) {
    fprintf(stderr, "parse_int_bytes: bad args\n");
    return -1;
  }

  int sign = 1;
  size_t index = 0;

  if (buffer[0] == '-') {
    sign = -1;
    index++;
    if (index == text_len) {
      fprintf(stderr, "parse_int_bytes: only '-'\n");
      return -1;
    }
  }

  int value = 0;
  for (; index < text_len; index++) {
    if (buffer[index] < '0' || buffer[index] > '9') {
      fprintf(stderr, "parse_int_bytes: non-digit byte=0x%02x at index=%zu\n",
              buffer[index], index);
      return -1;
    }

    int digit = buffer[index] - '0';

    if (value > (INT_MAX - digit) / 10) {
      fprintf(stderr, "parse_int_bytes: overflow\n");
      return -1;
    }

    value = value * 10 + digit;
  }

  *out_value = value * sign;
  return 0;
}

redis_command_e
lookup_redis_command(uint8_t* argv0, size_t argv0_len) {
  for(size_t i = 0; i < COMMANDS_TOTAL; i++) {
    if(command_equals(argv0, argv0_len, (char *)command_table[i].cmd_text) != -1) {
      return command_table[i].cmd_enum;
    }
  }

  return REDIS_CMD_UNKNOWN;
}

redis_cmd_set_options_e
lookup_set_option(uint8_t* argv_i, size_t argv_i_len) {
  if(command_equals(argv_i, argv_i_len, "EX") != -1) {
    return SET_EX;
  }

  if(command_equals(argv_i, argv_i_len, "PX") != -1) {
    return SET_PX;
  }

  return UNKONWN_OPTION;
}

static int
command_equals(uint8_t* command_text, size_t command_len, char* expected_text) {
  if (!command_text || !expected_text) {
    return -1;
  }

  size_t expected_text_len = strlen(expected_text);
  if (expected_text_len != command_len) {
    return -1;
  }

  for (size_t i = 0; i < command_len; i++) {
    if (ascii_to_upper(command_text[i]) != ascii_to_upper((uint8_t)expected_text[i])) {
      return -1;
    }
  }

  return 1;
}

static uint8_t
ascii_to_upper(uint8_t ch) {
  if(ch >= 'a' && ch <= 'z') {
    return (uint8_t)(ch - ('a' - 'A'));
  }

  return ch;
}

long long
get_time_ms() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);

  return (long long)ts.tv_sec * 1000LL + (long long)(ts.tv_nsec / 1000000LL);
}

long
get_time_sec() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);

  return (long)ts.tv_sec;
}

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
  {"LPOP",    REDIS_CMD_LPOP},
  {"BLPOP",   REDIS_CMD_BLPOP},
  {"BRPOP",   REDIS_CMD_BRPOP}
};

#define COMMANDS_TOTAL (sizeof(command_table)/sizeof(command_table[0]))

resp_data_t*
init_resp_data() {
  resp_data_t* parsed_data = calloc(1, sizeof(*parsed_data));
  if(parsed_data == NULL) {
    return NULL;
  }

  parsed_data->cmd = REDIS_CMD_UNKNOWN;

  return parsed_data;
}

void
destroy_resp_data(resp_data_t* parsed_data) {
  if(parsed_data == NULL) {
    return;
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

// ****************** parse_timeout_ms_bytes is AI generated ******************
int
parse_timeout_ms_bytes(const uint8_t* buffer, size_t text_len, long long* out_ms) {
  if(buffer == NULL || text_len == 0 || out_ms == NULL) {
    fprintf(stderr, "parse_timeout_ms: bad args\n");
    return -1;
  }

  size_t i = 0;

  if(buffer[i] == '-') {
    fprintf(stderr, "parse_timeout_ms: negative timeout not allowed\n");
    return -1;
  }

  long long whole = 0;
  long long frac = 0;
  int frac_digits = 0;
  int saw_digit = 0;
  int seen_dot = 0;

  for(; i < text_len; i++) {
    uint8_t ch = buffer[i];

    if(ch >= '0' && ch <= '9') {
      saw_digit = 1;
      int digit = ch - '0';

      if(!seen_dot) {
        if(whole > (LLONG_MAX - digit) / 10) {
          fprintf(stderr, "parse_timeout_ms: overflow in whole part\n");
          return -1;
        }
        whole = whole * 10 + digit;
      } else {
        // Support up to millisecond precision: 0.1, 0.25, 0.250
        if(frac_digits >= 3) {
          fprintf(stderr, "parse_timeout_ms: too many fractional digits\n");
          return -1;
        }
        frac = frac * 10 + digit;
        frac_digits++;
      }
      continue;
    }

    if(ch == '.') {
      if(seen_dot) {
        fprintf(stderr, "parse_timeout_ms: multiple dots\n");
        return -1;
      }
      seen_dot = 1;
      continue;
    }

    fprintf(stderr, "parse_timeout_ms: invalid byte=0x%02x at index=%zu\n", ch, i);
    return -1;
  }

  if(!saw_digit) {
    fprintf(stderr, "parse_timeout_ms: no digits\n");
    return -1;
  }

  if(whole > LLONG_MAX / 1000) {
    fprintf(stderr, "parse_timeout_ms: overflow in ms conversion\n");
    return -1;
  }

  long long ms = whole * 1000;

  if(frac_digits == 1) {
    ms += frac * 100;   // 0.2 => 200 ms
  } else if(frac_digits == 2) {
    ms += frac * 10;    // 0.25 => 250 ms
  } else if(frac_digits == 3) {
    ms += frac;         // 0.250 => 250 ms
  }

  *out_ms = ms;
  return 0;
}

// ******************************************************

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

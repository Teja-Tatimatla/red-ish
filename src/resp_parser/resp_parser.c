#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#include "resp_parser.h"
#include "../resp_utils/resp_utils.h"

int
parse_resp_request(uint8_t* buffer, size_t buffer_len, parsed_resp_data_t* resp_data) {
  if (!buffer || buffer_len == 0) {
    return -1;
  }

  if (init_parsed_resp_data_struct(resp_data) == -1) {
    return -1;
  }

  if (buffer[0] != RESP_ARRAY) {
    return -1;
  }

  size_t header_crlf_index = 0;
  if (find_crlf_index(buffer, buffer_len, &header_crlf_index) == -1) {
    return -1;
  }

  size_t header_length = header_crlf_index + 2;
  size_t header_text_length = header_crlf_index - 1;

  int number_of_args = 0;
  if (parse_int_bytes(buffer + 1, header_text_length, &number_of_args) == -1) {
    return -1;
  }

  if (number_of_args <= 0 || number_of_args > MAX_RESP_ARGUMENTS) {
    return -1;
  }

  resp_data->argc = (size_t)number_of_args;
  resp_data->cursor = header_length;

  for (size_t index = 0; index < (size_t)number_of_args; index++) {
    if (parse_bulk_strings(buffer + resp_data->cursor, buffer_len - resp_data->cursor, resp_data, index) == -1) {
      return -1;
    }
  }

  resp_data->cmd = lookup_redis_command(resp_data->argv[0], resp_data->argv_len[0]);
  return 0;
}

int
parse_bulk_strings(uint8_t *buffer, size_t buffer_len, parsed_resp_data_t *resp_data, size_t index) {
  if (!buffer || buffer_len == 0 || !resp_data || index >= MAX_RESP_ARGUMENTS) {
    return -1;
  }

  if(buffer[0] != RESP_BULK_STRING) {
    return -1;
  }

  size_t header_crlf_index = 0;
  if(find_crlf_index(buffer, buffer_len, &header_crlf_index) == -1) {
    return -1;
  }

  size_t header_length = header_crlf_index + 2;
  size_t header_text_len = header_crlf_index - 1;

  int bulk_str_len = 0;
  if(parse_int_bytes(buffer + 1, header_text_len, &bulk_str_len) == -1) {
    return -1;
  }

  /*
   * Reject null bulk strings and negatives.
   * Command names and regular args must be actual bulk strings
   * as per specigication.
   */
  if(bulk_str_len < 0) {
    return -1;
  }

  // Sanity check 01
  if(buffer_len < header_length + bulk_str_len + 2) {
    return -1;
  }

  // Sanity check 02
  if(buffer[header_length + bulk_str_len] != '\r' ||
    buffer[header_length + bulk_str_len + 1] != '\n') {
    return -1;
  }

  resp_data->argv[index] = buffer + header_length;
  resp_data->argv_len[index] = (size_t)bulk_str_len;
  resp_data->cursor += header_length + bulk_str_len + 2;

  return 0;
}

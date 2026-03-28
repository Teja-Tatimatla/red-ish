#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "resp_response_builder.h"
#include "../connection/connection.h"

static void build_error_response(buffer_t* write_buffer, char* err_txt);
static void build_simple_string_response(buffer_t* write_buffer, char* text, size_t text_len);
static int build_bulk_string_response(buffer_t* write_buffer, uint8_t* text, size_t text_len);

int
build_resp_response(connection_t* connection) {
  if(connection == NULL || connection->resp_data == NULL) {
    return 0;
  }

  buffer_t* write_buffer = connection->write_buffer;
  resp_data_t* resp_data = connection->resp_data;

  switch(resp_data->cmd) {
    case REDIS_CMD_PING:
      if(resp_data->argc != 1) {
        build_error_response(write_buffer, "ERR incorrect number of arguments for 'PING'");
        return 1;
      }
      build_simple_string_response(write_buffer, "PONG", 4);
      return 1;

    case REDIS_CMD_ECHO:
      if(resp_data->argc != 2) {
        build_error_response(write_buffer, "ERR incorrect number of arguments for 'ECHO");
        return 1;
      }
      build_bulk_string_response(write_buffer, resp_data->argv[1], resp_data->argv_len[1]);
      return 1;

    case REDIS_CMD_UNKNOWN:
    default:
      build_error_response(write_buffer, "ERR unknown command");
      return 1;
  }

  return 0;
}

/* Build -MESSAGE\r\n */
static void
build_error_response(buffer_t* write_buffer, char* err_txt) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  size_t err_txt_len = strlen(err_txt);

  // 1(resp type) + err_txt_len + 2(\r\c) + 1(\0)
  //*response_len = 1 + err_txt_len + 2 + 1;

  buffer[0] = '-';
  memcpy(buffer + 1, err_txt, err_txt_len);
  memcpy(buffer + 1 + err_txt_len, "\r\n", 2);
  write_buffer->length = 1 + err_txt_len + 2;
  //resp_response_buffer[1 + err_txt_len + 2] = '\0';

  return;
}

/* Build +TEXT\r\n */
static void
build_simple_string_response(buffer_t* write_buffer, char* text, size_t text_len) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  // 1(resp type) + text_len + 2(\r\c) + 1(\0)
  //*response_len = 1 + text_len + 2 + 1;

  buffer[0] = '+';
  memcpy(buffer + 1, text, text_len);
  memcpy(buffer + 1 + text_len, "\r\n", 2);
  write_buffer->length = 1 + text_len + 2;
  //resp_response_buffer[1 + text_len + 2] = '\0';

  return;
}

/* Build $LEN\r\nTEXT\r\n */
static int
build_bulk_string_response(buffer_t* write_buffer, uint8_t* text, size_t text_len) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  char header[64];
  int header_len = snprintf(header, sizeof(header), "$%zu\r\n", text_len);
  if(header_len < 0) {
    return 0;
  }

  // *response_len = header_len + text_len + 2 + 1;

  memcpy(buffer, header, (size_t)header_len);
  memcpy(buffer + header_len, text, text_len);
  memcpy(buffer + header_len + text_len, "\r\n", 2);
  write_buffer->length = header_len + text_len + 2;
  //resp_response_buffer[header_len + text_len + 2] = '\0';

  return 1;
}

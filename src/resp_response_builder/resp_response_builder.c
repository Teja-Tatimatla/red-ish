#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "resp_response_builder.h"

static uint8_t* build_error_response(char* err_txt, size_t* response_len);
static uint8_t* build_simple_string_response(char* text, size_t text_len, size_t* response_len);
static uint8_t* build_bulk_string_response(uint8_t* text, size_t text_len, size_t* response_len);

uint8_t*
build_resp_response(parsed_resp_data_t* resp_data, size_t* response_len) {
  if(!resp_data) {
    return build_error_response("ERR invalid request", response_len);
  }

  switch(resp_data->cmd) {
    case REDIS_CMD_PING:
      if(resp_data->argc != 1) {
        return build_error_response("ERR incorrect number of arguments for 'PING'", response_len);
      }
      return build_simple_string_response("PONG", 4, response_len);

    case REDIS_CMD_ECHO:
      if(resp_data->argc != 2) {
        return build_error_response("ERR incorrect number of arguments for 'ECHO", response_len);
      }
      return build_bulk_string_response(resp_data->argv[1], resp_data->argv_len[1], response_len);

    case REDIS_CMD_UNKNOWN:
    default:
      return build_error_response("ERR unknown command", response_len);
  }
}

/* Build -MESSAGE\r\n */
static uint8_t*
build_error_response(char* err_txt, size_t* response_len) {
  size_t err_txt_len = strlen(err_txt);

  // 1(resp type) + err_txt_len + 2(\r\c) + 1(\0)
  //*response_len = 1 + err_txt_len + 2 + 1;
  *response_len = 1 + err_txt_len + 2;
  uint8_t* resp_response_buffer = (uint8_t *)malloc(*response_len);
  if(resp_response_buffer == NULL) {
    return NULL;
  }

  resp_response_buffer[0] = '-';
  memcpy(resp_response_buffer + 1, err_txt, err_txt_len);
  memcpy(resp_response_buffer + 1 + err_txt_len, "\r\n", 2);
  //resp_response_buffer[1 + err_txt_len + 2] = '\0';

  return resp_response_buffer;
}

/* Build +TEXT\r\n */
static uint8_t*
build_simple_string_response(char* text, size_t text_len, size_t* response_len) {
  // 1(resp type) + text_len + 2(\r\c) + 1(\0)
  //*response_len = 1 + text_len + 2 + 1;
  *response_len = 1 + text_len + 2;
  uint8_t* resp_response_buffer = (uint8_t *)malloc(*response_len);
  if(resp_response_buffer == NULL) {
    return NULL;
  }

  resp_response_buffer[0] = '+';
  memcpy(resp_response_buffer + 1, text, text_len);
  memcpy(resp_response_buffer + 1 + text_len, "\r\n", 2);
  //resp_response_buffer[1 + text_len + 2] = '\0';

  return resp_response_buffer;
}

/* Build $LEN\r\nTEXT\r\n */
uint8_t* build_bulk_string_response(uint8_t* text, size_t text_len, size_t* response_len) {
  char header[64];
  int header_len = snprintf(header, sizeof(header), "$%zu\r\n", text_len);
  if(header_len < 0) {
    return NULL;
  }

  // *response_len = header_len + text_len + 2 + 1;
  *response_len = header_len + text_len + 2;
  uint8_t* resp_response_buffer = (uint8_t *)malloc(*response_len);
  if(resp_response_buffer == NULL) {
    return NULL;
  }

  memcpy(resp_response_buffer, header, (size_t)header_len);
  memcpy(resp_response_buffer + header_len, text, text_len);
  memcpy(resp_response_buffer + header_len + text_len, "\r\n", 2);
  //resp_response_buffer[header_len + text_len + 2] = '\0';

  return resp_response_buffer;
}

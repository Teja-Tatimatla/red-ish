#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "resp_response_builder_utils.h"

/* Build simple string +TEXT\r\n */
void
build_simple_string_response(buffer_t* write_buffer, char* text, size_t text_len) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  // 1(resp type) + text_len + 2(\r\c) + 1(\0)
  //*response_len = 1 + text_len + 2 + 1;

  // TODO: Check buffer capacity before writing to it
  buffer[0] = '+';
  memcpy(buffer + 1, text, text_len);
  memcpy(buffer + 1 + text_len, "\r\n", 2);
  write_buffer->length = 1 + text_len + 2;
  //resp_response_buffer[1 + text_len + 2] = '\0';

  return;
}

/* Build error -MESSAGE\r\n */
void
build_error_response(buffer_t* write_buffer, char* err_txt) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  size_t err_txt_len = strlen(err_txt);

  // 1(resp type) + err_txt_len + 2(\r\c) + 1(\0)
  //*response_len = 1 + err_txt_len + 2 + 1;

  // TODO: Check buffer capacity before writing to it
  buffer[0] = '-';
  memcpy(buffer + 1, err_txt, err_txt_len);
  memcpy(buffer + 1 + err_txt_len, "\r\n", 2);
  write_buffer->length = 1 + err_txt_len + 2;
  //resp_response_buffer[1 + err_txt_len + 2] = '\0';

  return;
}

/* Build bulk string $LEN\r\nTEXT\r\n */
int
build_bulk_string_response(buffer_t* write_buffer, uint8_t* text, size_t text_len) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  char header[64];
  int header_len = snprintf(header, sizeof(header), "$%zu\r\n", text_len);
  if(header_len < 0) {
    return 0;
  }

  // *response_len = header_len + text_len + 2 + 1;

  // TODO: Check buffer capacity before writing to it
  memcpy(buffer, header, (size_t)header_len);
  memcpy(buffer + header_len, text, text_len);
  memcpy(buffer + header_len + text_len, "\r\n", 2);
  write_buffer->length = header_len + text_len + 2;
  //resp_response_buffer[header_len + text_len + 2] = '\0';

  return 1;
}

/* Build integer :int\r\n */
int
build_integer_response(buffer_t* write_buffer, int integer) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  size_t buffer_capacity = write_buffer->capacity - write_buffer->cursor;

  // TODO: Check buffer capacity before writing to it
  int bytes_written = snprintf((char *)buffer, buffer_capacity, ":%d\r\n", integer);
  if(bytes_written < 0) {
    return 0;
  }
  write_buffer->length = bytes_written;
  return 1;
}

/* Build null bulk string $-1\r\n */
int
build_null_bulk_string_response(buffer_t* write_buffer) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;

  // TODO: Check buffer capacity before writing to it
  memcpy(buffer, "$-1\r\n", 5);
  write_buffer->length = 5;
  return 1;
}

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "resp_response_builder_utils.h"
#include "../data_structures/linked_list.h"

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

/* Build empty array *0\r\n */
int
build_empty_array(buffer_t* write_buffer) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;

  // TODO: Check buffer capacity before writing to it
  memcpy(buffer, "*0\r\n", 4);
  write_buffer->length = 4;
  return 1;
}

/* Build null array *-1\r\n */
int
build_null_array(buffer_t* write_buffer) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;

  // TODO: Check buffer capacity before writing to it
  memcpy(buffer, "*-1\r\n", 5);
  write_buffer->length = 5;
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

// ****** Command specific responses ******
/* Build array response *2\r\n$5\r\nhello\r\n$5\r\nworld\r\n */
// Move this to generic array builder
int
build_array_response_for_lrange(buffer_t* write_buffer, list_node_t* node, size_t span) {
  if (node == NULL) {
    build_empty_array(write_buffer);
    return 1;
  }

  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  char header[64];
  int header_len = snprintf(header, sizeof(header), "*%zu\r\n", span + 1);
  if(header_len < 0) {
    return 0;
  }

  // TODO: Check buffer capacity before writing to it
  memcpy(buffer, header, (size_t)header_len);

  size_t cursor_copy = write_buffer->cursor;
  write_buffer->cursor += header_len;
  // keeping track of buffer length
  size_t buffer_len = header_len;

  list_node_t* curr = node;
  for(size_t i = 0; i <= span; i++) {
    if(build_bulk_string_response(write_buffer, (uint8_t *)curr->value, curr->value_len) == 0) {
      return 0;
    }
    // build_bulk_string_response() sets the buffer length to the number of bytes it has written
    // Move the cursor so that build_bulk_string_response() writes to the correct location
    write_buffer->cursor += write_buffer->length;
    buffer_len += write_buffer->length;
    curr = curr->next;
  }

  // Restore actual cursor and length
  write_buffer->cursor = cursor_copy;
  write_buffer->length = buffer_len;
  return 1;
}

// TODO: Write a generic array bulder instead of writing command specific array builders
int
build_array_response_for_lpop(buffer_t* write_buffer, linked_list_t* linked_list, int elements_to_remove) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  size_t cursor_copy = write_buffer->cursor;
  size_t buffer_len;

  char header[64];
  int header_len = snprintf(header, sizeof(header), "*%d\r\n", elements_to_remove);
  if(header_len < 0) {
    return 0;
  }

  memcpy(buffer, header, header_len);
  write_buffer->cursor += header_len;
  buffer_len = header_len;

  if(elements_to_remove > linked_list->length) {
    elements_to_remove = linked_list->length;
  }

  list_node_t* curr = linked_list->head;
  for(int i = 0; i < elements_to_remove && curr != NULL; i++) {
    list_node_t* next = curr->next;
    if(build_bulk_string_response(write_buffer, (uint8_t *)curr->value, curr->value_len) == 0) {
      return 0;
    }
    write_buffer->cursor += write_buffer->length;
    buffer_len += write_buffer->length;

    if(pop_elements_from_list(linked_list, 1, 0) == 0) {
      return 0;
    }
    curr = next;
  }

  write_buffer->cursor = cursor_copy;
  write_buffer->length = buffer_len;

  return 1;
}

// TODO: Write a generic array bulder instead of writing command specific array builders
int
build_array_response_for_blpop_brpop(buffer_t* write_buffer, char* list_key, size_t list_key_len, char* popped_val, size_t popped_val_len) {
  uint8_t* buffer = write_buffer->buffer + write_buffer->cursor;
  size_t cursor_copy = write_buffer->cursor;
  size_t buffer_len;

  char header[64];
  int header_len = snprintf(header, sizeof(header), "*2\r\n");
  if(header_len < 0) {
    return 0;
  }

  memcpy(buffer, header, header_len);
  write_buffer->cursor += header_len;
  buffer_len = header_len;

  if(build_bulk_string_response(write_buffer, (uint8_t *)list_key, list_key_len) == 0) {
    return 0;
  }
  write_buffer->cursor += write_buffer->length;
  buffer_len += write_buffer->length;

  if(build_bulk_string_response(write_buffer, (uint8_t *)popped_val, popped_val_len) == 0) {
    return 0;
  }
  write_buffer->cursor += write_buffer->length;
  buffer_len += write_buffer->length;


  write_buffer->cursor = cursor_copy;
  write_buffer->length = buffer_len;
  return 1;
}

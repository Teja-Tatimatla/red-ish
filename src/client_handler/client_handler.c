// TODO: Refine the handler functions
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>

#include "../connection/connection.h"

int
read_all(connection_t* connection) {
  ssize_t read_bytes;
  int fd = connection->connection_fd;
  uint8_t* read_buff = connection->read_buffer->buffer;
  size_t cursor = connection->read_buffer->cursor;
  size_t buff_len = connection->read_buffer->capacity - cursor;

  while (buff_len > 0) {
    read_bytes = recv(fd, read_buff + cursor, buff_len, 0);

    if (read_bytes < 0) {
      if (errno == EINTR) {
        continue;
      }
      if (errno == EAGAIN || errno == EWOULDBLOCK) {
        connection->read_buffer->cursor = cursor;
        return 1;
      }
      printf("Failed to read client data: %s\n", strerror(errno));
      return -1;
    }

    if (read_bytes == 0) {
      connection->read_buffer->cursor = cursor;
      return 0;
    }

    cursor += (size_t)read_bytes;
    buff_len -= (size_t)read_bytes;
    connection->read_buffer->cursor = cursor;
  }

  return 1;
}

int
write_all(connection_t* connection) {
  ssize_t bytes_written;
  int fd = connection->connection_fd;
  uint8_t* write_buff = connection->write_buffer->buffer;
  size_t capacity = connection->write_buffer->capacity;
  size_t cursor = connection->write_buffer->cursor;
  size_t length = connection->write_buffer->length;

  // Flush pending bytes
  while (cursor < length) {
    bytes_written = send(fd, write_buff + cursor, length - cursor, 0);

    if (bytes_written < 0) {
      if (errno == EINTR) {
        continue;
      }

      if (errno == EAGAIN || errno == EWOULDBLOCK) {
        connection->write_buffer->cursor = cursor;
        connection->write_buffer->length = length;
        return 1;
      }

      printf("Failed to write data to client: %s\n", strerror(errno));
      return -1;
    }

    if (bytes_written == 0) {
      return 0;
    }

    cursor += (size_t)bytes_written;
    connection->write_buffer->cursor = cursor;
  }

  // Everything was sent
  connection->write_buffer->cursor = 0;
  connection->write_buffer->length = 0;

  return 1;
}

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>

#include "../connection/connection.h"

int
read_all(connection_t* connection) {
    int read_bytes;
    int fd = connection->connection_fd;
    uint8_t* read_buff = connection->read_buffer->buffer;
    size_t cursor = connection->read_buffer->cursor;
    size_t buff_len = (connection->read_buffer->capacity - cursor);
    for(;;) {
        read_bytes = recv(fd, (read_buff + cursor), buff_len, 0);
        if(read_bytes < 0) {
            if(errno == EAGAIN || errno == EWOULDBLOCK) {
                return 1;
            }
            printf("Failed to read client data: %s\n", strerror(errno));
            return -1;
        }

        if(read_bytes == 0) {
            return 0;
        }

        if(read_bytes > 0) {
            read_buff += read_bytes;
            buff_len -= read_bytes;
            if(buff_len <= 0) {
                return 1;
            }
        }
    }
}

int
write_all(connection_t* connection) {
    int bytes_written;
    int fd = connection->connection_fd;
    uint8_t* write_buff = connection->write_buffer->buffer;
    size_t cursor = connection->write_buffer->cursor;

    char response[] = "+PONG\r\n";
    __ptr_t* dest = memcpy(write_buff, &response, strlen(response));
    if(dest == NULL) {
        printf("Failed to copy response to buffer: %s\n", strerror(errno));
        return -1;
    }
    size_t bytes_to_write = strlen(response);

    for(;;) {
        bytes_written = send(fd, (write_buff + cursor), bytes_to_write, 0);
        if(bytes_written < 0) {
            if(errno == EAGAIN || errno == EWOULDBLOCK) {
                return 1;
            }
            printf("Failed to write data to client: %s\n", strerror(errno));
            return -1;
        }

        if(bytes_written == 0) {
            return 0;
        }

        if(bytes_written > 0) {
            cursor += bytes_written;
            bytes_to_write -= bytes_written;
        }
    }
}

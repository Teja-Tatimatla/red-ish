#ifndef CONNECTION_H
#define CONNECTION_H

#include "../buffer/buffer.h"

typedef struct {
    int connection_fd;
    buffer_t* read_buffer;
    buffer_t* write_buffer;
} connection_t;

connection_t* init_connection(int fd);
void destroy_connection(connection_t* connection);

#endif

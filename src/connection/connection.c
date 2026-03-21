#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#include "connection.h"
#include "../buffer/buffer.h"

connection_t*
init_connection(int fd) {
    connection_t* connection = (connection_t *)malloc(sizeof(*connection));
    if(connection == NULL) {
        printf("Falied to allocate memory for connection: %s\n", strerror(errno));
        return NULL;
    }

    connection->connection_fd = fd;
    connection->read_buffer = init_buffer();
    connection->write_buffer = init_buffer();
    if(connection-> read_buffer == NULL || connection->write_buffer == NULL) {
        printf("Failed to allocate buffer for connection: %s\n", strerror(errno));
        destroy_buffer(connection->read_buffer);
        destroy_buffer(connection->write_buffer);
        free(connection);
        return NULL;
    }

    return connection;
}

void
destroy_connection(connection_t* connection) {
    if(connection == NULL) {
        return;
    }

    close(connection->connection_fd);
    destroy_buffer(connection->read_buffer);
    destroy_buffer(connection->write_buffer);
    free(connection);

    return;
}

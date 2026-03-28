#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "buffer.h"
#include "../config.h"

buffer_t*
init_buffer() {
    buffer_t* buffer = malloc(sizeof(*buffer));
    if(buffer == NULL) {
        printf("Failed to allocate buffer: %s\n", strerror(errno));
        return NULL;
    }

    buffer->buffer = malloc(BUFFER_CAPACITY * sizeof(char));
    if(buffer->buffer == NULL) {
        printf("Failed to allocate buffer memory: %s\n", strerror(errno));
        free(buffer);
        return NULL;
    }
    buffer->capacity = BUFFER_CAPACITY;
    buffer->cursor = 0;
    buffer->length = 0;

    return buffer;
}

void
destroy_buffer(buffer_t* buffer) {
    if(buffer == NULL) {
        return;
    }

    free(buffer->buffer);
    buffer->buffer = NULL;
    free(buffer);
    return;
}

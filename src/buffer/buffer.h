#ifndef BUFFER_H
#define BUFFER_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint8_t* buffer;
    size_t capacity;
    size_t cursor;
    size_t length;
} buffer_t;

buffer_t* init_buffer(void);
void destroy_buffer(buffer_t* buffer);

#endif

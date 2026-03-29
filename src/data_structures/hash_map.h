#ifndef HASH_MAP_H
#define HASH_MAP_H

#include <stddef.h>

#include "../config.h"

typedef struct node_t node_t;
typedef struct node_t {
  node_t* next;
  char* key;
  char* value;
  size_t key_len;
  size_t value_len;
} node_t;

node_t** init_hash_map();
int set_store(char* key, size_t key_len, char* value, size_t value_len, node_t** store);
node_t* get_store(char* key, size_t key_len, node_t** store);
void destroy_hash_map(node_t** store);
#endif

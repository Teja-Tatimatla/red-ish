#ifndef STORE_MANAGER_H
#define STORE_MANAGER_H

#include <stddef.h>

#include "../config.h"
#include "../buffer/buffer.h"
#include "../resp_parser/resp_parser.h"

typedef struct node_t node_t;
typedef struct node_t {
  node_t* next;
  char* key;
  char* value;
  size_t key_len;
  size_t value_len;
  long long timer;
  redis_cmd_set_options_e option;
} node_t;

node_t** init_hash_map();
int set_store(buffer_t* write_buffer, resp_data_t* resp_data, node_t** store);
node_t* get_store(char* key, size_t key_len, node_t** store);
void destroy_hash_map(node_t** store);
#endif

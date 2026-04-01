#ifndef HASH_MAP_MANAGER_H
#define HASH_MAP_MANAGER_H

#include <stddef.h>

#include "../config.h"
#include "../buffer/buffer.h"
#include "../resp_parser/resp_parser.h"

typedef struct map_node_t map_node_t;
typedef struct map_node_t {
  map_node_t* next;
  char* key;
  char* value;
  size_t key_len;
  size_t value_len;
  long long timer;
  redis_cmd_set_options_e option;
} map_node_t;

map_node_t** init_hash_map();
int set_map(resp_data_t* resp_data, map_node_t** store);
map_node_t* get_map(char* key, size_t key_len, map_node_t** store);
void destroy_hash_map(map_node_t** store);
#endif

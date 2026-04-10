#ifndef CMD_SET_GET_H
#define CMD_SET_GET_H

#include "../../buffer/buffer.h"
#include "../../config.h"

typedef struct resp_data_t resp_data_t;
typedef struct map_node_t map_node_t;
typedef struct hash_map_container_t hash_map_container_t;

typedef enum {
  UNKONWN_OPTION,
  NONE,
  SET_PX,
  SET_EX
} redis_cmd_set_options_e;

typedef struct {
  void* value;
  size_t value_len;
  long long timer;
  redis_cmd_set_options_e option;
} set_value_with_options_t;


int respond_to_set(buffer_t* write_buffer, resp_data_t* resp_data, hash_map_container_t* map_container);
int respond_to_get(buffer_t* write_buffer, resp_data_t* resp_data, hash_map_container_t* map_container);

void free_key(void* key, size_t key_len);
void free_value(void* value, size_t value_len, value_structure_e value_struct);
void* copy_value(void* value, size_t value_len, value_structure_e value_struct);
#endif

#ifndef HASH_MAP_H
#define HASH_MAP_H

#include <stddef.h>

#include "../config.h"
#include "../buffer/buffer.h"
#include "../resp_parser/resp_parser.h"

typedef struct map_node_t {
  void* key;
  size_t key_len;
  void* value;
  size_t value_len;
  value_structure_e value_struct;
  struct map_node_t* next;
  unsigned long hash;
} map_node_t;

typedef unsigned long (*hash_fn_t)(const void* key, size_t key_len);
typedef int (*compare_keys_t)(const void* val_1, size_t val_1_len, const void* val_2, size_t val_2_len);
typedef void (*free_key_t)(void* key, size_t key_len);
typedef void (*free_val_t)(void* value, size_t val_len, value_structure_e value_struct);
typedef void* (*copy_key_t)(const void* key, size_t key_len);
typedef void* (*copy_value_t)(void* value, size_t value_len, value_structure_e value_struct);

typedef struct {
  hash_fn_t hash_function;
  compare_keys_t compare_keys;
  free_key_t free_key;
  free_val_t free_value;
  copy_key_t copy_key;
  copy_value_t copy_value;
} map_operations_t;

typedef struct hash_map_container_t {
  map_node_t** hash_map;
  size_t length;
  size_t capacity;
  map_operations_t map_ops;
} hash_map_container_t;

hash_map_container_t* init_hash_map(hash_fn_t hash_fn, compare_keys_t compare_keys,
                                    free_key_t free_key, free_val_t free_value, copy_key_t copy_key,
                                    copy_value_t copy_value);
void destroy_hash_map(hash_map_container_t* map_container);
int set_map(hash_map_container_t* map_container,
            const void* key, size_t key_len, const void* value,
            size_t value_len, value_structure_e value_struct);
map_node_t* get_map(hash_map_container_t* map_container, const void* key, size_t key_len);
void delete_node(hash_map_container_t* map_container, map_node_t* node, const void* key, size_t key_len);
void destroy_node(const map_operations_t* map_ops, map_node_t* node);
#endif

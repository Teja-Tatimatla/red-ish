#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hash_map.h"
#include "../config.h"

static int resize_and_rehash(hash_map_container_t* map_container);

hash_map_container_t*
init_hash_map(hash_fn_t hash_fn,
              compare_keys_t compare_keys,
              free_key_t free_key,
              free_val_t free_value,
              copy_key_t copy_key,
              copy_value_t copy_value) {

  if (hash_fn == NULL || compare_keys == NULL || free_key == NULL ||
      free_value == NULL || copy_key == NULL || copy_value == NULL) {
    return NULL;
  }

  hash_map_container_t* map_container = calloc(1, sizeof(*map_container));
  if(map_container == NULL) {
    return NULL;
  }

  map_container->hash_map = calloc(INITIAL_HASH_MAP_CAPACITY, sizeof(*map_container->hash_map));
  if(map_container->hash_map == NULL) {
    free(map_container);
    return NULL;
  }

  map_container->capacity = INITIAL_HASH_MAP_CAPACITY;

  map_container->map_ops.hash_function = hash_fn;
  map_container->map_ops.compare_keys = compare_keys;
  map_container->map_ops.free_key = free_key;
  map_container->map_ops.free_value = free_value;
  map_container->map_ops.copy_key = copy_key;
  map_container->map_ops.copy_value = copy_value;

  return map_container;
}

void
destroy_node(const map_operations_t* map_ops, map_node_t* node) {
  if(node == NULL || map_ops == NULL) {
    return;
  }

  if(node->key != NULL) {
    map_ops->free_key(node->key, node->key_len);
  }

  if(node->value != NULL) {
    map_ops->free_value(node->value, node->value_len, node->value_struct);
  }

  free(node);
  return;
}

void
destroy_hash_map(hash_map_container_t* map_container) {
  if(map_container == NULL) {
    return;
  }

  map_node_t** map = map_container->hash_map;
  for(size_t i = 0; i < map_container->capacity; i++) {
    map_node_t* curr = map[i];
    while(curr != NULL) {
      map_node_t* next = curr->next;
      destroy_node(&map_container->map_ops, curr);
      curr = next;
    }
  }

  free(map);
  free(map_container);
}

static map_node_t*
init_node() {
  map_node_t* node = calloc(1, sizeof(*node));
  if(node == NULL) {
    return NULL;
  }

  return node;
}

static int
check_map_resize(hash_map_container_t* map_container) {
  if(map_container == NULL) {
    return 0;
  }

  size_t threshold = (map_container->capacity * HASH_MAP_MAX_LOAD_NUM) / HASH_MAP_MAX_LOAD_DEN;
  if(threshold == 0) {
    threshold = 1;
  }

  if((map_container->length + 1) <= threshold) {
    return 1;
  }

  return resize_and_rehash(map_container);
}

static int
resize_and_rehash(hash_map_container_t* map_container) {
  if(map_container == NULL) {
    return 0;
  }

  size_t new_capacity = map_container->capacity * 2;

  map_node_t** new_map = calloc(new_capacity, sizeof(*new_map));
  if(new_map == NULL) {
    return 0;
  }

  for(size_t i = 0; i < map_container->capacity; i++) {
    map_node_t* curr = map_container->hash_map[i];

    while(curr != NULL) {
      map_node_t* next = curr->next;

      int new_index = curr->hash & (new_capacity - 1);

      curr->next = new_map[new_index];
      new_map[new_index] = curr;

      curr = next;
    }
  }

  free(map_container->hash_map);
  map_container->hash_map = new_map;
  map_container->capacity = new_capacity;

  return 1;
}

int // TODO: Check for capacity and re-hash
set_map(hash_map_container_t* map_container, const void* key, size_t key_len,
        const void* value, size_t value_len, value_structure_e value_struct) {
  if(map_container == NULL || key == NULL || value == NULL) {
    return -1;
  }

  if(check_map_resize(map_container) == 0) {
    return -1;
  }

  unsigned long hash = map_container->map_ops.hash_function(key, key_len);
  int index = (int)(hash & (map_container->capacity - 1));

  map_node_t** map = map_container->hash_map;
  map_operations_t map_ops = map_container->map_ops;

  // Index is unoccupied
  if(map[index] == NULL) {
    map_node_t* node = init_node();
    if(node == NULL) {
      return -1;
    }

    node->key = map_ops.copy_key(key, key_len);
    node->key_len = key_len;
    if (node->key == NULL) {
      destroy_node(&map_ops, node);
      return -1;
    }

    node->value = map_ops.copy_value((void *)value, value_len, value_struct);
    node->value_len = value_len;
    if (node->value == NULL) {
      destroy_node(&map_ops, node);
      return -1;
    }
    node->value_struct = value_struct;
    node->hash = hash;

    map[index] = node;
    map_container->length++;
    return 1;
  }

  // Collision
  map_node_t* curr = map[index];
  while(curr != NULL) {
    // If key exists, update the value
    if(map_ops.compare_keys(curr->key, curr->key_len, key, key_len)) {

      void* new_value = map_ops.copy_value((void *)value, value_len, value_struct);
      if(new_value == NULL) {
       return -1;
      }
      map_ops.free_value(curr->value, curr->value_len, curr->value_struct);

      curr->value = new_value;
      curr->value_len = value_len;
      curr->value_struct = value_struct;
      curr->hash = hash;
      return 1;
    }
    // Break if it's the last node to add tail
    if (curr->next == NULL) {
      break;
    }
    curr = curr->next;
  }

  // Key deosn't exist, add a node to the tail
  map_node_t* node = init_node();
  if(node == NULL) {
    return -1;
  }

  node->key = map_ops.copy_key(key, key_len);
  if(node->key == NULL) {
    destroy_node(&map_ops, node);
    return -1;
  }
  node->key_len = key_len;

  node->value = map_ops.copy_value((void *)value, value_len, value_struct);
  if (node->value == NULL) {
    destroy_node(&map_ops, node);
    return -1;
  }
  node->value_len = value_len;
  node->value_struct = value_struct;
  node->hash = hash;

  curr->next = node;
  map_container->length++;
  return 1;
}

map_node_t*
get_map(hash_map_container_t* map_container, const void* key, size_t key_len) {
  if(map_container == NULL || key == NULL) {
    return NULL;
  }

  map_operations_t map_ops = map_container->map_ops;
  map_node_t** map = map_container->hash_map;

  unsigned long hash = map_ops.hash_function(key, key_len);
  int index = (int)(hash & (map_container->capacity - 1));

  if (map == NULL || index >= map_container->capacity || map[index] == NULL) {
    return NULL;
  }

  map_node_t* curr = map[index];
  while(curr != NULL) {
    if(map_ops.compare_keys(curr->key, curr->key_len, key, key_len)) {
      return curr;
    }

    curr = curr->next;
  }

  return NULL;
}

void
delete_node(hash_map_container_t* map_container, map_node_t* node, const void* key, size_t key_len) {
  if(map_container == NULL || key == NULL) {
    return;
  }

  map_node_t** map = map_container->hash_map;
  map_operations_t map_ops = map_container->map_ops;

  unsigned long hash = map_container->map_ops.hash_function(key, key_len);
  int index = (int)(hash & (map_container->capacity - 1));

  if (map == NULL || index >= map_container->capacity || map[index] == NULL) {
    return;
  }

  map_node_t* curr = map[index];
  map_node_t* prev = NULL;
  while(curr != NULL) {
    if(map_ops.compare_keys(curr->key, curr->key_len, key, key_len)) {
      if(prev == NULL) {
        map[index] = curr->next;
      } else {
        prev->next = curr->next;
      }

      destroy_node(&map_ops, curr);
      map_container->length--;
      return;
    }
    prev = curr;
    curr = curr->next;
  }
}

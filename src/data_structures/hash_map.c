#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "hash_map.h"
#include "../config.h"

hash_map_container_t*
init_hash_map(hash_fn_t hash_fn,
              compare_keys_t compare_keys,
              free_key_t free_key,
              free_val_t free_value,
              copy_key_t copy_key,
              copy_value_t copy_value) {
  hash_map_container_t* map_container = (hash_map_container_t*)malloc(sizeof(*map_container));
  if(map_container == NULL) {
    printf("Failed to initialize hash map container: %s\n", strerror(errno));
    return NULL;
  }

  map_container->hash_map = malloc(INITIAL_HASH_MAP_CAPACITY * sizeof(*map_container->hash_map));
  if(map_container->hash_map == NULL) {
    printf("Failed to initialize hash map: %s\n", strerror(errno));
    return NULL;
  }

  for(size_t i = 0; i < INITIAL_HASH_MAP_CAPACITY; i++) {
    map_container->hash_map[i] = NULL;
  }

  map_container->length = 0;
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
destroy_hash_map(hash_map_container_t* map_container) {
  if(map_container == NULL) {
    return;
  }

  map_node_t** map = map_container->hash_map;
  for(size_t i = 0; i < map_container->length; i++) {
    map_node_t* curr = map[i];
    while(curr != NULL) {
      map_node_t* next = curr->next;
      map_container->map_ops.free_key(curr->key, curr->key_len);
      map_container->map_ops.free_value(curr->value, curr->value_len, curr->value_struct);
      free(curr);
      curr = next;
    }
  }

  free(map);
  free(map_container);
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

static map_node_t*
init_node() {
  map_node_t* node = (map_node_t *)malloc(sizeof(*node));
  if(node == NULL) {
    printf("Error while creating a hash map node: %s\n", strerror(errno));
    return NULL;
  }

  node->next = NULL;
  node->value = NULL;

  return node;
}

int // TODO: Check for capacity and re-hash
set_map(hash_map_container_t* map_container, const void* key, size_t key_len,
        const void* value, size_t value_len, value_structure_e value_struct) {
  if(map_container == NULL || key == NULL || value == NULL) {
    printf("Invalid args for set_map\n");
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

    map[index] = node;
    map_container->length++;
    return 1;
  }

  // Collision
  map_node_t* curr = map[index];
  while(curr != NULL) {
    // If key exists, update the value
    if(map_ops.compare_keys(curr->key, curr->key_len, key, key_len)) {
      map_ops.free_value(curr->value, curr->value_len, curr->value_struct);

      curr->value = map_ops.copy_value((void *)value, value_len, value_struct);
      curr->value_len = value_len;
      curr->value_struct = value_struct;
      map_container->length++;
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

  curr->next = node;
  map_container->length++;
  return 1;
}


map_node_t*
get_map(hash_map_container_t* map_container, const void* key, size_t key_len, size_t* index_out) {
  if(map_container == NULL || key == NULL) {
    printf("Invalid args for get_store\n");
    return NULL;
  }

  map_operations_t map_ops = map_container->map_ops;
  map_node_t** map = map_container->hash_map;

  unsigned long hash = map_ops.hash_function(key, key_len);
  int index = (int)(hash & (map_container->capacity - 1));

  if (map == NULL || index >= map_container->capacity || map[index] == NULL) {
    return NULL;
  }
  *index_out = index;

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
delete_node(hash_map_container_t* map_container, size_t index, const void* key, size_t key_len) {
  if(map_container == NULL || key == NULL) {
    return;
  }

  map_node_t** map = map_container->hash_map;
  map_operations_t map_ops = map_container->map_ops;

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

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "hash_map.h"
#include "../config.h"

static unsigned long djb2_hash_func(unsigned char *str, size_t str_len);
void destroy_node(node_t* node);

node_t**
init_hash_map() {
  node_t** store = (node_t**)malloc(MAX_HASH_MAP_LENGTH * sizeof(*store));
  if(store == NULL) {
    printf("Failed to initialize hash map: %s\n", strerror(errno));
    return NULL;
  }

  for(size_t i = 0; i < MAX_HASH_MAP_LENGTH; i++) {
    store[i] = NULL;
  }

  return store;
}

void
destroy_hash_map(node_t** store) {
  if(store == NULL) {
    return;
  }

  for(size_t i = 0; i < MAX_HASH_MAP_LENGTH; i++) {
    node_t* curr = store[i];
    while(curr != NULL) {
      node_t* next = curr->next;
      destroy_node(curr);
      curr = next;
    }
  }

  free(store);
}

void
destroy_node(node_t* node) {
  if(node == NULL) {
    return;
  }

  free(node->key);
  free(node->value);
  free(node);
  return;
}

static node_t*
init_node() {
  node_t* node = (node_t *)malloc(sizeof(*node));
  if(node == NULL) {
    printf("Error while creating a hash node: %s\n", strerror(errno));
    return NULL;
  }

  node->next = NULL;
  node->value = NULL;

  return node;
}

int
set_store(char* key, size_t key_len, char* value, size_t value_len, node_t** store) {
  // NULL values can not be stored
  if(key == NULL || value == NULL || store == NULL) {
    printf("Invalid args for set_store\n");
    return 0;
  }

  unsigned long hash = djb2_hash_func((unsigned char *)key, key_len);
  int index = (int)(hash & HASH_MASK);

  // Index is unoccupied
  if(store[index] == NULL) {
    node_t* node = init_node();
    if(node == NULL) {
      return 0;
    }

    node->key = malloc(key_len + 1);
    if (node->key == NULL) {
      free(node);
      return 0;
    }

    memcpy(node->key, key, key_len);
    node->key[key_len] = '\0';
    node->key_len = key_len;

    node->value = malloc(value_len + 1);
    if (node->value == NULL) {
      free(node->key);
      free(node);
      return 0;
    }

    memcpy(node->value, value, value_len);
    node->value[value_len] = '\0';
    node->value_len = value_len;

    store[index] = node;
    return 1;
  }

  // Collision
  node_t* curr = store[index];
  while(curr != NULL) {
    // If key exists, update the value
    if(curr->key_len == key_len && strncmp(curr->key, key, key_len) == 0) {
      char* new_val = malloc(value_len + 1);
      if (new_val == NULL){
        return 0;
      }

      memcpy(new_val, value, value_len);
      new_val[value_len] = '\0';

      free(curr->value);
      curr->value = new_val;
      curr->value_len = value_len;
      return 1;
    }
    // Break if it's the last node to add tail
    if (curr->next == NULL) {
      break;
    }
    curr = curr->next;
  }

  // Key deosn't exist, add a node to the tail
  node_t* node = init_node();
  if(node == NULL) {
    return 0;
  }

  node->key = malloc(key_len + 1);
  if (node->key == NULL) {
    free(node);
    return 0;
  }

  memcpy(node->key, key, key_len);
  node->key[key_len] = '\0';
  node->key_len = key_len;

  node->value = malloc(value_len + 1);
  if (node->value == NULL) {
    free(node->key);
    free(node);
    return 0;
  }

  memcpy(node->value, value, value_len);
  node->value[value_len] = '\0';
  node->value_len = value_len;

  curr->next = node;
  return 1;
}

// TODO: Rewrite
node_t*
get_store(char* key, size_t key_len, node_t** store) {
  if(key == NULL || store == NULL) {
    printf("Invalid args for get_store\n");
    //Differentiate from missing key
    return NULL;
  }

  unsigned long hash = djb2_hash_func((unsigned char *)key, key_len);
  int index = (int)(hash & HASH_MASK);

  if(index >= MAX_HASH_MAP_LENGTH || index < 0 || store[index] == NULL) {
    return NULL;
  }

  node_t* node = store[index];
  if(node->key_len == key_len && strncmp(node->key, key, key_len) == 0) {
    return node;
  }

  return NULL;
}


static unsigned long
djb2_hash_func(unsigned char *str, size_t str_len) {
  unsigned long hash = 5381;

  for (size_t i = 0; i < str_len; i++) {
    // (hash << 5) + hash = hash * 33
    hash = ((hash << 5) + hash) + str[i];
  }

  return hash;
}

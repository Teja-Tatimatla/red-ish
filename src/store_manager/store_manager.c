#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "store_manager.h"
#include "../config.h"
#include "../resp_utils/resp_utils.h"
#include "../resp_response_builder/resp_response_builder_utils.h"

static unsigned long djb2_hash_func(unsigned char *str, size_t str_len);
void destroy_node(node_t* node);
static int process_set_options(buffer_t* write_buffer, resp_data_t* resp_data, node_t* node);
static int get_store_check_timer(node_t* node);
static void delete_node(node_t** store, node_t* node, size_t index, int is_external_chain);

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
  node->option = NONE;

  return node;
}

int
set_store(buffer_t* write_buffer, resp_data_t* resp_data, node_t** store) {
  // NULL values can not be stored
  if(resp_data == NULL || store == NULL) {
    printf("Invalid args for set_store\n");
    return -1;
  }

  int is_option_present = 0;
  if(resp_data->argc == 5) {
    is_option_present = 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  uint8_t* value = resp_data->argv[2];
  size_t value_len = resp_data->argv_len[2];

  unsigned long hash = djb2_hash_func((unsigned char *)key, key_len);
  int index = (int)(hash & HASH_MASK);

  // Index is unoccupied
  if(store[index] == NULL) {
    node_t* node = init_node();
    if(node == NULL) {
      return -1;
    }

    node->key = malloc(key_len + 1);
    if (node->key == NULL) {
      free(node);
      return -1;
    }

    memcpy(node->key, key, key_len);
    node->key[key_len] = '\0';
    node->key_len = key_len;

    node->value = malloc(value_len + 1);
    if (node->value == NULL) {
      free(node->key);
      free(node);
      return -1;
    }

    memcpy(node->value, value, value_len);
    node->value[value_len] = '\0';
    node->value_len = value_len;

    // Doing this before adding the node to the store, else if process_set_options() fails
    // the node has to be deleted from the store.
    if(is_option_present == 1) {
      if(process_set_options(write_buffer, resp_data, node) == 0) {
        destroy_node(node);
        // returning 1 because the error has been handled
        return 0;
      }
    }
    store[index] = node;
    return 1;
  }

  // Collision
  node_t* curr = store[index];
  while(curr != NULL) {
    // If key exists, update the value
    if(curr->key_len == key_len && strncmp(curr->key, (char *)key, key_len) == 0) {
      char* new_val = malloc(value_len + 1);
      if (new_val == NULL){
        return -1;
      }

      memcpy(new_val, value, value_len);
      new_val[value_len] = '\0';

      // Doing this before setting new values, else if process_set_options() fails
      // the node has to be restored.
      if(is_option_present == 1) {
        if(process_set_options(write_buffer, resp_data, curr) == 0) {
          destroy_node(curr);
          // returning 1 because the error has been handled
          return 0;
        }
      }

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
    return -1;
  }

  node->key = malloc(key_len + 1);
  if (node->key == NULL) {
    free(node);
    return -1;
  }

  memcpy(node->key, key, key_len);
  node->key[key_len] = '\0';
  node->key_len = key_len;

  node->value = malloc(value_len + 1);
  if (node->value == NULL) {
    free(node->key);
    free(node);
    return -1;
  }

  memcpy(node->value, value, value_len);
  node->value[value_len] = '\0';
  node->value_len = value_len;

  // Doing this before adding the node to the store, else if process_set_options() fails
  // the node has to be deleted from the store.
  if(is_option_present == 1) {
    if(process_set_options(write_buffer, resp_data, node) == 0) {
      destroy_node(node);
      // returning 1 because the error has been handled
      return 0;
    }
  }

  curr->next = node;
  return 1;
}

// Re-think this function, try to avoid build_error_respponse() here for design consistency
static int
process_set_options(buffer_t* write_buffer, resp_data_t* resp_data, node_t* node) {
  long long time_now;
  int timer;
  uint8_t* cmd = resp_data->argv[3];
  size_t cmd_len = resp_data->argv_len[3];

  uint8_t* timer_bytes = resp_data->argv[4];
  size_t timer_butes_len = resp_data->argv_len[4];

  node->option = lookup_set_option(cmd, cmd_len);
  switch (node->option) {
    case SET_EX:
      time_now = get_time_sec();
      if(parse_int_bytes(timer_bytes, timer_butes_len, &timer) == -1) {
        build_error_response(write_buffer, "ERR invalid argument for EX");
        return 0;
      }
      break;

    case SET_PX:
      time_now = get_time_ms();
      if(parse_int_bytes(timer_bytes, timer_butes_len, &timer) == -1) {
        build_error_response(write_buffer, "ERR invalid argument for PX");
        return 0;
      }
      break;

    case UNKONWN_OPTION:
    default:
      build_error_response(write_buffer, "ERR invalid option for SET");
      return 0;
  }

  node->timer = time_now + timer;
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
    if(get_store_check_timer(node) == 1) {
      delete_node(store, node, index, 0);
      return NULL;
    }
    return node;
  }

  // In case of collision
  node_t* curr = node->next;
  while(curr != NULL) {
    if(curr->key_len == key_len && strncmp(curr->key, key, key_len) == 0) {
      if(get_store_check_timer(node) == 1) {
        delete_node(store, node, index, 1);
        return NULL;
      }
      return curr;
    }

    curr = curr->next;
  }

  return NULL;
}

static int
get_store_check_timer(node_t* node) {
  if(node->option == NONE) {
    return 0;
  }

  long long time_now;
  switch(node->option) {
    case SET_EX:
      time_now = get_time_sec();
      break;

    case SET_PX:
      time_now = get_time_ms();
      break;

    case UNKONWN_OPTION:
    default:
      return -1;
  }

  if(time_now > node->timer) {
    return 1;
  }
  return 0;
}

static void
delete_node(node_t** store, node_t* node, size_t index, int is_external_chain) {
  if(is_external_chain == 0) {
    destroy_node(node);
    store[index] = NULL;
    return;
  }

  node_t* prev = NULL;
  node_t* curr = store[index];
  char* target_key = node->key;
  size_t target_key_len = node->key_len;

  while(curr != NULL && curr->key_len != target_key_len && strncmp(curr->key, target_key, target_key_len) != 0) {
    prev = curr;
    curr = curr->next;
  }

  node_t* next = curr->next;
  prev->next = next;

  destroy_node(curr);
  return;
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

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "set_get.h"
#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_utils/resp_utils.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"
#include "../../data_structures/hash_map.h"

set_value_with_options_t* init_set_value_with_options_struct(uint8_t* value, size_t value_len);
static int check_timeout(set_value_with_options_t* value);
int set_timer(set_value_with_options_t* set_data, resp_data_t* resp_data);

int
respond_to_set(buffer_t* write_buffer, resp_data_t* resp_data, hash_map_container_t* map_container) {
  if(resp_data->argc != 3 && resp_data->argc != 5) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'SET'");
    return 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];

  uint8_t* value = resp_data->argv[2];
  size_t value_len = resp_data->argv_len[2];

  int set_store_status;
  if(resp_data->argc == 3) {
    set_store_status = set_map(map_container, key, key_len, value, value_len, SIMPLE);
  } else {
    set_value_with_options_t* value_struct = init_set_value_with_options_struct(value, value_len);
    if(set_timer(value_struct, resp_data) == 0) {
      map_container->map_ops.free_value(value_struct, sizeof(*value_struct), TIMER);
      build_error_response(write_buffer, "ERR incorrect number of arguments for 'SET'");
      return 1;
    }
    size_t value_struct_len = sizeof(*value);
    set_store_status = set_map(map_container,key, key_len, value_struct, value_struct_len, TIMER);
  }

  if(set_store_status == -1) {
    build_error_response(write_buffer, "ERR could not set key");
    return 1;
  }

  build_simple_string_response(write_buffer, "OK", 2);
  return 1;
}


int
respond_to_get(buffer_t* write_buffer, resp_data_t* resp_data, hash_map_container_t* map_container) {
  if(resp_data->argc != 2) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'GET'");
    return 1;
  }

  uint8_t* key = resp_data->argv[1];
  size_t key_len = resp_data->argv_len[1];
  size_t index;
  map_node_t* node = get_map(map_container, key, key_len, &index);

  if(node == NULL) {
    build_null_bulk_string_response(write_buffer);
    return 1;
  }

  if(node->value_struct == SIMPLE) {
    build_bulk_string_response(write_buffer, (uint8_t *)node->value, node->value_len);
    return 1;
  }

  set_value_with_options_t* value_struct = (set_value_with_options_t *)node->value;
  if(check_timeout(value_struct)) {
    delete_node(map_container, index, key, key_len);
    build_null_bulk_string_response(write_buffer);
    return 1;
  }

  build_bulk_string_response(write_buffer, (uint8_t *)value_struct->value, value_struct->value_len);
  return 1;

}

set_value_with_options_t*
init_set_value_with_options_struct(uint8_t* value, size_t value_len) {
  set_value_with_options_t* set_data = (set_value_with_options_t*)malloc(sizeof(*set_data));
  if(set_data == NULL) {
    return NULL;
  }

  set_data->value = malloc(value_len);
  if(set_data->value == NULL) {
    return NULL;
  }

  memcpy(set_data->value, value, value_len);
  set_data->value_len = value_len;

  return set_data;
}

int
set_timer(set_value_with_options_t* set_data, resp_data_t* resp_data) {
  if(set_data == NULL || resp_data == NULL) {
    return 0;
  }
  long long time_now;
  int timeout;

  uint8_t* cmd = resp_data->argv[3];
  size_t cmd_len = resp_data->argv_len[3];

  uint8_t* timer_bytes = resp_data->argv[4];
  size_t timer_bytes_len = resp_data->argv_len[4];

  set_data->option = lookup_set_option(cmd, cmd_len);
  switch (set_data->option) {
    case SET_EX:
      time_now = get_time_sec();
      if(parse_int_bytes(timer_bytes, timer_bytes_len, &timeout) == -1) {
        return 0;
      }
      break;

    case SET_PX:
      time_now = get_time_ms();
      if(parse_int_bytes(timer_bytes, timer_bytes_len, &timeout) == -1) {
        return 0;
      }
      break;

    case UNKONWN_OPTION:
    default:
      return 0;
  }

  set_data->timer = time_now + timeout;
  return 1;
}

static int
check_timeout(set_value_with_options_t* value) {
  if(value->option == NONE) {
    return 0;
  }

  long long time_now;
  switch(value->option) {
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

  if(time_now > value->timer) {
    return 1;
  }
  return 0;
}

unsigned long
djb2_hash_func(const void* key, size_t str_len) {
  char* str = (char *)key;
  unsigned long hash = 5381;

  for (size_t i = 0; i < str_len; i++) {
    // (hash << 5) + hash = hash * 33
    hash = ((hash << 5) + hash) + str[i];
  }

  return hash;
}

int
compare_keys(const void* key_1, size_t key_1_len, const void* key_2, size_t key_2_len) {
  if(key_1_len == key_2_len && strncmp((char *)key_1, (char *)key_2, key_2_len) == 0) {
    return 1;
  }

  return 0;
}

void
free_key(void* key, size_t key_len) {
  if(key == NULL) {
    return;
  }

  free(key);
}

void
free_value(void* value, size_t value_len, value_structure_e value_struct) {
  if(value == NULL) {
    return;
  }

  if(value_struct == SIMPLE) {
    free(value);
    return;
  }

  set_value_with_options_t* value_w_opts = (set_value_with_options_t *)value;
  if(value_w_opts->value != NULL) {
    free(value_w_opts->value);
  }

  free(value);
}

void*
copy_key(const void* key, size_t key_len) {
  void* key_copy = malloc(key_len);
  if(key_copy == NULL) {
    return NULL;
  }

  memcpy(key_copy, key, key_len);
  return key_copy;
}

void*
copy_value(void* value, size_t value_len, value_structure_e value_struct) {
  if(value_struct == SIMPLE) {
    uint8_t* value_copy = malloc(value_len);
    if(value_copy == NULL) {
      return NULL;
    }

    memcpy(value_copy, value, value_len);
    return value_copy;
  }

  return value;
}

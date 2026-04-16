#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <sys/timerfd.h>

#include "blpop_brpop.h"
#include "../../store/store.h"
#include "../../resp_utils/resp_utils.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"
#include "../../data_structures/min_heap.h"
#include "../../data_structures/hash_map.h"

static int blpop_brpop_res_helper(buffer_t* write_buffer, linked_list_t* list, char* value, size_t value_len, int direction);
int arm_blpop_timerfd(void);

int
compare_nodes_blpop_min_heap(void* node_1, void* node_2) {
  if(node_1 == NULL || node_2 == NULL) {
    return -1;
  }

  blpop_brpop_timer_entry_t* timer_entry_1 = (blpop_brpop_timer_entry_t*)node_1;
  blpop_brpop_timer_entry_t* timer_entry_2 = (blpop_brpop_timer_entry_t*)node_2;

  if(timer_entry_1->deadline_ms >= timer_entry_2->deadline_ms) {
    return 1;
  }

  return 0;
}

int
respond_to_blpop_brpop(connection_t* connection, resp_data_t* resp_data, hash_map_container_t* list_container, int direction) {
  if(resp_data->argc < 3) {
    build_error_response(connection->write_buffer, "ERR incorrect number of arguments for 'BLPOP'");
    return 1;
  }

  linked_list_t* wait_list[resp_data->argc - 2];
  size_t wait_list_len = 0;

  uint8_t* list_key;
  size_t list_key_len;

  for(size_t i = 1; i < resp_data->argc - 1; i++) {
    list_key = resp_data->argv[i];
    list_key_len = resp_data->argv_len[i];

    map_node_t* node = get_map(list_container, list_key, list_key_len);
    if(node == NULL) {
      // If the list isn't present, create an empty list and wait on it
      linked_list_t* list = init_linked_list((char *)list_key, list_key_len);
      if(list == NULL) {
        build_error_response(connection->write_buffer, "ERR BLPOP failed");
        return 1;
      }
      if(set_map(list_container, list_key, list_key_len, list, sizeof(*list), LINKED_LIST) == -1) {
        build_error_response(connection->write_buffer, "ERR BLPOP failed");
        return 1;
      }
      wait_list[wait_list_len] = list;
      wait_list_len++;
      continue;
    }

    linked_list_t* list = (linked_list_t *)node->value;
    if(list->length == 0) {
      wait_list[wait_list_len] = list;
      wait_list_len++;
      continue;
    }

    list_node_t* elem_to_pop = (direction == 1) ? list->tail: list->head;
    return blpop_brpop_res_helper(connection->write_buffer, list, elem_to_pop->value, elem_to_pop->value_len, direction);
  }

  // Handle wait list
  if(wait_list_len > 0) {
    connection->connection_state.is_blocked = 1;
    connection->connection_state.direction = direction;

    /*
     * Every new blocking request gets a fresh generation
     */
    connection->connection_state.block_gen++;

    for(size_t i = 0; i < wait_list_len; i++) {
      list_node_t* node;
      if((node = add_element(wait_list[i]->client_wait_list, connection, sizeof(void*), 1, 1)) == NULL) {
        return 0;
      }


      wait_list_t* wait_list_struct = init_wait_list(wait_list[i], node);
      if(wait_list_struct == NULL) {
        return 0;
      }
      connection->connection_state.wait_list[connection->connection_state.wait_list_len] = wait_list_struct;
      connection->connection_state.wait_list_len++;
    }

    uint8_t* timeout_bytes = resp_data->argv[resp_data->argc - 1];
    size_t timeout_bytes_len = resp_data->argv_len[resp_data->argc - 1];
    long long timeout_ms = 0;

    if(parse_timeout_ms_bytes(timeout_bytes, timeout_bytes_len, &timeout_ms) == -1) {
      connection->connection_state.is_blocked = 0;
      //TODO: Remove elements added above/clean up
      build_error_response(connection->write_buffer, "ERR timeout is not an integer or out of range");
      return 1;
    }

    if(timeout_ms > 0) {
      long long deadline_ms = get_time_ms() + timeout_ms;

      blpop_brpop_timer_entry_t* timer_entry = calloc(1, sizeof(*timer_entry));
      if(timer_entry == NULL) {
        connection->connection_state.is_blocked = 0;
        build_error_response(connection->write_buffer, "ERR failed to allocate timer entry");
        return 1;
      }

      timer_entry->connection = connection;
      timer_entry->deadline_ms = deadline_ms;
      timer_entry->block_gen = connection->connection_state.block_gen;

      if(push_min_heap(store.blpop_wait_manager->min_heap, timer_entry) == 0) {
        connection->connection_state.is_blocked = 0;
        //TODO: Remove elements added above/clean up
        free(timer_entry);
        build_error_response(connection->write_buffer, "ERR failed to push to min heap");
        return 1;
      } else {
        // Arm after a successful heap insert
       arm_blpop_timerfd();
      }
    }
  }

  return 1;
}

static int
blpop_brpop_res_helper(buffer_t* write_buffer, linked_list_t* list, char* value, size_t value_len, int direction) {
  if(list == NULL || value == NULL || write_buffer == NULL) {
    return 0;
  }

  if(build_array_response_for_blpop_brpop(write_buffer, list->key, list->key_len, value, value_len) == 0) {
    return 0;
  }

  if(pop_elements_from_list(list, 1, direction) == 0) {
    build_error_response(write_buffer, "ERR BLPOP failed");
    return 1;
  }

  return 1;
}

blpop_brpop_wait_manager_t*
init_blpop_wait_manager(const map_operations_t* map_ops) {
  blpop_brpop_wait_manager_t* blpop_wait_manger = calloc(1, sizeof(*blpop_wait_manger));
  if(blpop_wait_manger == NULL) {
    return NULL;
  }

  if((blpop_wait_manger->min_heap = init_min_heap(compare_nodes_blpop_min_heap)) == NULL) {
    return NULL;
  }

  return blpop_wait_manger;
}

void
destroy_blpop_wait_manager(blpop_brpop_wait_manager_t* blpop_wait_manager) {
  if(blpop_wait_manager == NULL) {
    return;
  }

  if(blpop_wait_manager->min_heap != NULL) {
   free(blpop_wait_manager->min_heap);
  }
}


static int
disarm_timerfd(int timer_fd) {
  struct itimerspec spec = {0};
  return timerfd_settime(timer_fd, 0, &spec, NULL);
}

int
arm_blpop_timerfd(void) {
  if (store.blpop_wait_manager == NULL ||
    store.blpop_wait_manager->min_heap == NULL ||
    get_min_heap_len(store.blpop_wait_manager->min_heap) == 0) {
    return disarm_timerfd(store.timer_fd);
  }

  blpop_brpop_timer_entry_t* entry = (blpop_brpop_timer_entry_t*)get_min(store.blpop_wait_manager->min_heap);
  if(entry == NULL) {
    return disarm_timerfd(store.timer_fd);
  }

  long long now_ms = get_time_ms();
  long long delta_ms = entry->deadline_ms - now_ms;

  if (delta_ms < 0) {
    delta_ms = 0;
  }

  struct itimerspec spec = {0};
  spec.it_value.tv_sec = delta_ms / 1000;
  spec.it_value.tv_nsec = (delta_ms % 1000) * 1000000LL;

  return timerfd_settime(store.timer_fd, 0, &spec, NULL);
}

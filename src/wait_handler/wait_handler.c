#include <stdlib.h>
#include <stddef.h>
#include <sys/epoll.h>

#include "../store/store.h"
#include "../utils/utils.h"
#include "../client_handler/client_handler.h"
#include "../connection/connection.h"
#include "../data_structures/min_heap.h"
#include "../resp_response_builder/resp_response_builder_utils.h"

#include <stdio.h>

void blpop_brpop_timer_check();

void
wait_handler() {
  blpop_brpop_timer_check();
  return;
}

void
blpop_brpop_timer_check() {
  if(store.blpop_wait_manager == NULL ||
     store.blpop_wait_manager->min_heap == NULL) {
    return;
  }

  min_heap_t* min_heap = store.blpop_wait_manager->min_heap;
  if(get_min_heap_len(min_heap) == 0) {
    return;
  }

  blpop_brpop_timer_entry_t* timer_entry = (blpop_brpop_timer_entry_t*)get_min(min_heap);
  if(timer_entry == NULL) {
    return;
  }

  while(timer_entry->deadline_ms <= get_time_ms()) {
    timer_entry = (blpop_brpop_timer_entry_t*)pop_min_heap(min_heap);
    if(timer_entry == NULL) {
      break;
    }

    connection_t* connection = timer_entry->connection;

    if(connection == NULL || connection->connection_state.is_blocked == 0 ||
      connection->connection_state.wait_list_len == 0 ||
      timer_entry->block_gen != connection->connection_state.block_gen) {
      free(timer_entry);
      timer_entry = (blpop_brpop_timer_entry_t*)get_min(min_heap);
      if(timer_entry == NULL) {
        break;
      }
      continue;
    }

    int found = 0;

    size_t wait_list_len = connection->connection_state.wait_list_len;
    for(size_t i = 0; i < wait_list_len; i++) {
      wait_list_t* wait_list = connection->connection_state.wait_list[i];
      if(wait_list == NULL) {
        continue;
      }

      if(wait_list->list->length > 0 && found == 0) {
        found = 1;
      }

      list_node_t* node = wait_list->node;
      linked_list_t* client_wait_q = wait_list->list->client_wait_list;

      if(node->prev) {
        node->prev->next = node->next;
      } else {
        client_wait_q->head = node->next;
      }

      if(node->next) {
        node->next->prev = node->prev;
      } else {
        client_wait_q->tail = node->prev;
      }

      client_wait_q->length--;

      free(node);
      free(wait_list);
      connection->connection_state.wait_list[i] = NULL;
    }

    connection->connection_state.wait_list_len = 0;
    connection->connection_state.is_blocked = 0;

    if(found) {
      if(respond_to_blpop_brpop(connection,connection->resp_data, store.list_container, connection->connection_state.direction) == 0) {
        break;
      }
    } else {
      connection->read_buffer->cursor = 0;
      build_null_array(connection->write_buffer);
    }

    int write_status = write_all(connection);
    if(write_status < 0) {
      return;
    }
    connection->read_buffer->cursor = 0;

    struct epoll_event ev;
    ev.data.ptr = connection;

    if(connection->write_buffer->cursor < connection->write_buffer->length) {
      ev.events = EPOLLIN | EPOLLOUT | EPOLLET;
    } else {
      ev.events = EPOLLIN | EPOLLET;
      connection->resp_data->argc = 0;
      connection->resp_data->cmd = REDIS_CMD_UNKNOWN;
    }

    if(epoll_ctl(store.epoll_fd, EPOLL_CTL_MOD, connection->connection_fd, &ev) < 0) {
      return;
    }

    free(timer_entry);
    timer_entry = (blpop_brpop_timer_entry_t*)get_min(min_heap);
    if(timer_entry == NULL) {
      break;
    }
  }
  arm_blpop_timerfd();
}

void
blpop_brpop_timeout_check_0() {
  size_t ready_lists_len = store.blpop_wait_manager->ready_list_len;
  if(ready_lists_len == 0) {
    return;
  }

  linked_list_t** ready_lists = store.blpop_wait_manager->ready_lists;

  for(size_t i = 0; i < ready_lists_len; i++) {
    linked_list_t* list = ready_lists[i];
    if(!list) {
      continue;
    }

    while(list->length > 0 && list->client_wait_list->length > 0) {
      list_node_t* client_node = list->client_wait_list->head;
      connection_t* connection = (connection_t*)client_node->value;

      size_t wait_list_len = connection->connection_state.wait_list_len;
      for(size_t j = 0; j < wait_list_len; j++) {
        wait_list_t* wait_list = connection->connection_state.wait_list[j];
        list_node_t* node = wait_list->node;

        linked_list_t* client_wait_q = wait_list->list->client_wait_list;

        if(node->prev) {
          node->prev->next = node->next;
        } else {
          client_wait_q->head = node->next;
        }

        if(node->next) {
          node->next->prev = node->prev;
        } else {
          client_wait_q->tail = node->prev;
        }

        client_wait_q->length--;

        free(node);
        free(wait_list);
        connection->connection_state.wait_list[j] = NULL;
      }

      connection->connection_state.wait_list_len = 0;
      connection->connection_state.is_blocked = 0;

      if(respond_to_blpop_brpop(connection, connection->resp_data, store.list_container, connection->connection_state.direction) == 0) {
        break;
      }

      int write_status = write_all(connection);
      if(write_status < 0) {
        return;
      }
      connection->read_buffer->cursor = 0;

      struct epoll_event ev;
      ev.data.ptr = connection;

      if(connection->write_buffer->cursor < connection->write_buffer->length) {
        ev.events = EPOLLIN | EPOLLOUT | EPOLLET;
      } else {
        ev.events = EPOLLIN | EPOLLET;
        connection->resp_data->argc = 0;
        connection->resp_data->cmd = REDIS_CMD_UNKNOWN;
      }

      if(epoll_ctl(store.epoll_fd, EPOLL_CTL_MOD, connection->connection_fd, &ev) < 0) {
        return;
      }
    }
  }

  store.blpop_wait_manager->ready_list_len = 0;
  arm_blpop_timerfd();
}

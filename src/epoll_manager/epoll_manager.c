// TODO: Proper error handling
// TODO: Try to break the event loop into manageable functions
#include <stdio.h>
#include <sys/epoll.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/timerfd.h>

#include "../config.h"
#include "../utils/utils.h"
#include "../connection/connection.h"
#include "../socket_utils/socket_utils.h"
#include "../client_handler/client_handler.h"
#include "../resp_parser/resp_parser.h"
#include "../resp_response_builder/resp_response_builder.h"
#include "../store/store.h"
#include "../data_structures/hash_map.h"
#include "../data_structures/linked_list.h"
#include "../wait_handler/wait_handler.h"

static int timer_id = 0;

int
epoll_manager() {
  int server_fd, epoll_fd, number_of_ready_events, read_status, write_status;
  struct epoll_event listener_event, timer_event, events[MAX_EVENTS_PER_LOOP];

  // For epoll timer event
  int timer_fd = timerfd_create(CLOCK_MONOTONIC, 0);
  if(timer_fd < 0) {
    return -1;
  }
  if(set_fd_non_blocking(timer_fd) < 0) {
    return -1;
  }
  store.timer_fd = timer_fd;
  // Set the timer to zero initially (disarmed)
  struct itimerspec timer_spec = {0};
  timerfd_settime(timer_fd, 0, &timer_spec, NULL);

  setbuf(stdout, NULL);
  setbuf(stderr, NULL);

  printf("Initializing server\n");

  server_fd = init_listener();
  if(server_fd < 0) {
    printf("Failed to initialize server socket: %s\n", strerror(errno));
    return -1;
  }

  printf("Server listening on port %d...\n", PORT);

  epoll_fd = epoll_create1(__O_CLOEXEC);
  if(epoll_fd == -1) {
    printf("Failed to create epoll: %s\n", strerror(errno));
    return -1;
  }
  store.epoll_fd = epoll_fd;

  listener_event.events = EPOLLIN | EPOLLET;
  listener_event.data.ptr = NULL;
  if(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &listener_event) == -1) {
    printf("Failed to register epoll listener event: %s\n", strerror(errno));
    close(server_fd);
    close(epoll_fd);
    return -1;
  }

  timer_event.events = EPOLLIN | EPOLLET;
  timer_event.data.ptr = &timer_id;
  if(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, timer_fd, &timer_event) == -1) {
    printf("Failed to register epoll listener event: %s\n", strerror(errno));
    close(server_fd);
    close(epoll_fd);
    close(timer_fd);
    return -1;
  }

  for(;;) {
    number_of_ready_events = epoll_wait(epoll_fd, events, MAX_EVENTS_PER_LOOP, -1);

    if(number_of_ready_events < 0) {
      if(errno != EINTR) {
        printf("Failed to wait for epoll: %s\n", strerror(errno));
        return -1;
      }
    }

    for(int i = 0; i < number_of_ready_events; i++) {
      struct epoll_event* event = &events[i];
      connection_t* connection = event->data.ptr;
      uint32_t flags = event->events;
      resp_data_t resp_data;

      if(connection == (void*)&timer_id){
        uint64_t ticks;
        read(timer_fd, &ticks, sizeof(ticks));

        wait_handler();
        continue;
      }

      if(connection == NULL) {
        for(;;) {
          int client_fd = accept(server_fd, NULL, NULL);
          if(client_fd == -1) {
            if(errno == EAGAIN || errno == EWOULDBLOCK) {
              break;
            }
            printf("Failed to accept client connection: %s\n", strerror(errno));
            return -1;
          }

          if(client_fd > MAX_CONNECTION) {
            printf("Client is busy");
            close(client_fd);
            break;
          }

          if(set_fd_non_blocking(client_fd) < 0) {
            printf("Failed to set connection to non blocking: %s\n", strerror(errno));
            return -1;
          }

          connection_t* connection = init_connection(client_fd);
          if(connection == NULL) {
            printf("Failed to initialize client connection: %s\n", strerror(errno));
            close(client_fd);
            break;
          }

          struct epoll_event new_client_event;
          new_client_event.data.ptr = connection;
          new_client_event.events = EPOLLIN | EPOLLET;
          if(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &new_client_event) < 0) {
            printf("Couldn't add new client to epoll: %s\n", strerror(errno));
            break;
          }
        }
        continue;
      }

      if(flags & EPOLLIN) {
        read_status = read_all(connection);
        if(read_status == -1) {
          return -1;
        }

        if(read_status == 0) {
          if(epoll_ctl(epoll_fd, EPOLL_CTL_DEL, connection->connection_fd, NULL) < 0) {
            printf("Failed to delete event from the event list: %s\n", strerror(errno));
            return -1;
          }
          destroy_connection(connection);
          connection = NULL;
          printf("Client clossed the connection\n");
          continue;
        }

        if(read_status > 0) {
          int parse_status = parse_resp_request(connection);

          if(parse_status == -1) {
            // Handle error properly
            printf("Parsing Failed\n");
            return -1;
          }

          if(parse_status == 0) {
            continue;
          }

          int resp_res_builder_status = build_resp_response(connection);

          if(resp_res_builder_status == 0) {
            // Handle error properly
            printf("Failed to build response\n");
            return -1;
          }

          /*
           * If the client is blocked (from blpop, brpop, etc.,), continue, don't respond
           * but keep draining the read buffer (because epoll is in edge trigger mode)
           */
          if(connection->connection_state.is_blocked) {
            continue;
          }

          if (resp_res_builder_status == 1) {
            /*
            * Reset read buffer if it's reaching it's capacity
            * Caveat - Handle case when network buffer sends pending data with new data "prevData\r\n*2\r\nnewData"
            * Ideally behavior - Only reset the read buffer if it's at capacity
            */
            connection->read_buffer->cursor = 0;

            write_status = write_all(connection);
            if (write_status < 0) {
              if(errno == EPIPE) {
                if(epoll_ctl(epoll_fd, EPOLL_CTL_DEL, connection->connection_fd, NULL) < 0) {
                  printf("Failed to remove disconnected client's event from event list: %s\n", strerror(errno));
                  return -1;
                }

                destroy_connection(connection);
                connection = NULL;
                printf("Client disconnected: %s\n", strerror(errno));
                continue;
              }

              printf("Failed to write to client: %s\n", strerror(errno));
              return -1;
            }

            if (connection->write_buffer->cursor < connection->write_buffer->length) {
              event->events = EPOLLIN | EPOLLOUT | EPOLLET;
            } else {
              event->events = EPOLLIN | EPOLLET;
              connection->resp_data->argc = 0;
              connection->resp_data->cmd = REDIS_CMD_UNKNOWN;
            }

            if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, connection->connection_fd, event) < 0) {
              printf("Failed to update event after write handling: %s\n", strerror(errno));
              return -1;
            }
          }

          continue;
        }
      }

      if(flags & EPOLLOUT) {
        write_status = write_all(connection);
        if(write_status < 0) {
          if(errno == EPIPE) {
            if(epoll_ctl(epoll_fd, EPOLL_CTL_DEL, connection->connection_fd, NULL) < 0) {
              printf("Failed to remove disconnected client event from events list: %s\n", strerror(errno));
              return -1;
            }

            destroy_connection(connection);
            connection = NULL;
            continue;
          }

          printf("Failed to write to the client: %s\n", strerror(errno));
          return -1;
        }

        if (connection->write_buffer->cursor < connection->write_buffer->length) {
          event->events = EPOLLIN | EPOLLOUT | EPOLLET;
        } else {
          event->events = EPOLLIN | EPOLLET;
          connection->resp_data->argc = 0;
          connection->resp_data->cmd = REDIS_CMD_UNKNOWN;
        }

        if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, connection->connection_fd, event) < 0) {
          printf("Failed to modify event after writing to client: %s\n", strerror(errno));
          return -1;
        }
          continue;
      }

      if(flags & (EPOLLHUP | EPOLLERR)) {
        if(epoll_ctl(epoll_fd, EPOLL_CTL_DEL, connection->connection_fd, NULL) < 0) {
          printf("Failed to remove event from event list: %s\n", strerror(errno));
          return -1;
        }

        printf("Client disconnected");
        destroy_connection(connection);
        connection = NULL;
        continue;
      }
    }
  }

  close(server_fd);
  close(epoll_fd);
  destroy_hash_map(store.map_container);
  destroy_hash_map(store.list_container);
  return 0;
}

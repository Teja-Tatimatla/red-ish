// TODO: Rework the event loop
#include <stdio.h>
#include <sys/epoll.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../config.h"
#include "../connection/connection.h"
#include "../socket_utils/socket_utils.h"
#include "../client_handler/client_handler.h"
#include "../resp_parser/resp_parser.h"

int
epoll_manager() {
  int server_fd, epoll_fd, number_of_ready_events, bytes_read, bytes_written;
  struct epoll_event listener_event, events[MAX_EVENTS_PER_LOOP];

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

  listener_event.events = EPOLLIN | EPOLLET;
  listener_event.data.ptr = NULL;
  if(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &listener_event) == -1) {
    printf("Failed to register epoll listener event: %s\n", strerror(errno));
    close(server_fd);
    close(epoll_fd);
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
      parsed_resp_data_t resp_data;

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

          if(set_connection_non_blocking(client_fd) < 0) {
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
        // change variable bytes_read it's misleading
        bytes_read = read_all(connection);
        if(bytes_read == -1) {
          continue;
        }

        if(bytes_read == 0) {
          if(epoll_ctl(epoll_fd, EPOLL_CTL_DEL, connection->connection_fd, NULL) < 0) {
            printf("Failed to delete event from the event list: %s\n", strerror(errno));
            return -1;
          }
          destroy_connection(connection);
          connection = NULL;
          printf("Client clossed the connection\n");
          continue;
        }

        if(bytes_read > 0) {
          // Find a way to avoid this repeating code
          uint8_t* resp_buffer = connection->read_buffer->buffer;
          size_t buffer_length = connection->read_buffer->cursor;
          // *********************


          if (parse_resp_request(resp_buffer, buffer_length, &resp_data) == 0) {
            bytes_written = write_all(connection, &resp_data);
            if (bytes_written < 0) {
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

            size_t consumed = resp_data.cursor;
            size_t remaining = connection->read_buffer->cursor - consumed;

            if (remaining > 0) {
              memmove(connection->read_buffer->buffer, connection->read_buffer->buffer + consumed, remaining);
            }
            connection->read_buffer->cursor = remaining;

            if (connection->write_buffer->cursor < connection->write_buffer->length) {
              event->events = EPOLLIN | EPOLLOUT | EPOLLET;
            } else {
              event->events = EPOLLIN | EPOLLET;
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
        bytes_written = write_all(connection, NULL);
        if(bytes_written < 0) {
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
  return 0;
}

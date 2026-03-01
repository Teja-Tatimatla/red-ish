//TODO: error handling (some errors crash the server)
//TODO: split main into multiple files
//TODO: write accurate error messages
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <stdlib.h>

#define PORT 6379
#define BACKLOG 10
#define BUFFER_CAPACITY 4096
#define MAX_EVENTS_PER_LOOP 3000
#define MAX_CONNECTION 100000

typedef struct {
    uint8_t* buffer;
    size_t capacity;
    size_t current_position;
} buffer_t;

typedef struct {
    int connection_fd;
    buffer_t* read_buffer;
    buffer_t* write_buffer;
} connection_t;

static connection_t* init_connection(int fd); //Done
static void destroy_connection(connection_t* connection); //Done
static buffer_t* init_buffer(void); //Done
static void destroy_buffer(buffer_t* buffer); //Done
static int init_listner(void); //Done
static int set_connection_non_blocking(int fd); //Done
static int read_all(connection_t* connection);
static int write_all(connection_t* connection);

static connection_t* 
init_connection(int fd) {
    connection_t* connection = (connection_t *)malloc(sizeof(*connection));
    if(connection == NULL) {
        printf("Falied to allocate memory for connection: %s\n", strerror(errno));
        return NULL;
    }

    connection->connection_fd = fd;
    connection->read_buffer = init_buffer();
    connection->write_buffer = init_buffer();
    if(connection-> read_buffer == NULL || connection->write_buffer == NULL) {
        printf("Failed to allocate buffer for connection: %s\n", strerror(errno));
        destroy_buffer(connection->read_buffer);
        destroy_buffer(connection->write_buffer);
        free(connection);
        return NULL;
    }

    return connection;
}

static void
destroy_connection(connection_t* connection) {
    if(connection == NULL) {
        return;
    }

    close(connection->connection_fd);
    destroy_buffer(connection->read_buffer);
    destroy_buffer(connection->write_buffer);
    free(connection);

    return;
}

static buffer_t*
init_buffer() {
    buffer_t* buffer = malloc(sizeof(*buffer));
    if(buffer == NULL) {
        printf("Failed to allocate buffer: %s\n", strerror(errno));
        return NULL;
    }

    buffer->buffer = (char *)malloc(BUFFER_CAPACITY * sizeof(char));
    if(buffer->buffer == NULL) {
        printf("Failed to allocate buffer memory: %s\n", strerror(errno));
        free(buffer);
        return NULL;
    }
    buffer->capacity = BUFFER_CAPACITY;
    buffer->current_position = 0;

    return buffer;
}

static void
destroy_buffer(buffer_t* buffer) {
    if(buffer == NULL) {
        return;
    }

    free(buffer->buffer);
    free(buffer);
    return;
}

static int
init_listener() {
    int server_fd, reuse = 1;
    struct sockaddr_in server_socket_address;
    socklen_t server_sock_addr_struct_len;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd == -1) {
        printf("Failed to create listener socket: %s\n", strerror(errno));
        return -1;
    }

    if(setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1) {
        printf("Failed to set socket options: %s\n", strerror(errno));
        return -1;
    }

    server_socket_address = (struct sockaddr_in){
        .sin_family = AF_INET,
        .sin_port = ntohs(PORT),
        .sin_addr = { ntohl(INADDR_ANY)}
    };

    server_sock_addr_struct_len = (socklen_t)sizeof(server_socket_address);
    if(bind(server_fd, (struct sockaddr *)&server_socket_address, server_sock_addr_struct_len) == -1) {
        printf("Failed to bind listener socket: %s\n", strerror(errno));
        return -1;
    }

    if(listen(server_fd, BACKLOG) == -1) {
        printf("Error while listening: %s\n", strerror(errno));
        return -1;
    }

    if(set_connection_non_blocking(server_fd) == -1) {
        printf("Failed to set listening socket as non blocking: %s\n", strerror(errno));
        return -1;
    }

    return server_fd;
}

static int
set_connection_non_blocking(int fd) {
    int flags, status;

    flags = fcntl(fd, F_GETFL, 0);
    if(flags == -1) {
        printf("failed to get fd flags: %s\n", strerror(errno));
        return -1;
    }

    status = fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    if(status == -1) {
        printf("Failed to set non block flag on fd: %s\n", strerror(errno));
        return -1;
    }

    status = fcntl(fd, F_SETFD, flags | __O_CLOEXEC);
    if(status == -1) {
        printf("Failed to set close on exec flag on fd: %s\n", strerror(errno));
        return -1;
    }

    return status;
}

static int
read_all(connection_t* connection) {
    int read_bytes;
    int fd = connection->connection_fd;
    uint8_t* read_buff = connection->read_buffer->buffer;
    size_t cursor = connection->read_buffer->current_position;
    size_t buff_len = (connection->read_buffer->capacity - cursor);
    for(;;) {
        read_bytes = recv(fd, (read_buff + cursor), buff_len, 0);
        if(read_bytes < 0) {
            if(errno == EAGAIN || errno == EWOULDBLOCK) {
                return 1;
            }
            printf("Dailed to read client data: %s\n", strerror(errno));
            return -1;
        }

        if(read_bytes == 0) {
            return 0;
        }

        if(read_bytes > 0) {
            read_buff += read_bytes;
            buff_len -= read_bytes;
            if(buff_len <= 0) {
                return 1;
            }
        }
    }
}

static int
write_all(connection_t* connection) {
    int bytes_written;
    int fd = connection->connection_fd;
    uint8_t* write_buff = connection->write_buffer->buffer;
    size_t cursor = connection->write_buffer->current_position;

    char response[] = "+PONG\r\n";
    __ptr_t* dest = memcpy(connection->write_buffer->buffer, &response, strlen(response));
    if(dest == NULL) {
        printf("Failed to copy response to buffer: %s\n", strerror(errno));
        return -1;
    }
    size_t bytes_to_write = strlen(response);

    for(;;) {
        bytes_written = send(fd, (write_buff + cursor), bytes_to_write, 0);
        if(bytes_written < 0) {
            if(errno == EAGAIN || errno == EWOULDBLOCK) {
                return 1;
            }
            printf("Failed to write data to client: %s\n", strerror(errno));
            return -1;
        }

        if(bytes_written == 0) {
            return 0;
        }

        if(bytes_written > 0) {
            cursor += bytes_written;
            bytes_to_write -= bytes_written;
        }
    }
}

int
main() {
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
                    bytes_written = write_all(connection);
                    if(bytes_written == -1) {
                        if(errno == EPIPE) {
                            if(epoll_ctl(epoll_fd, EPOLL_CTL_DEL, connection->connection_fd, NULL) < 0) {
                                printf("Failed to remove disconnected client's event from event list: %s\n", strerror(errno));
                                return -1;
                            }

                            destroy_connection(connection);
                            connection == NULL;
                            printf("Client disconnected: %s\n", strerror(errno));
                            continue;
                        }

                        printf("Failed to write to client: %s\n", strerror(errno));
                        return -1;
                    }

                    if(bytes_written > 0) {
                        event->events = EPOLLIN | EPOLLOUT | EPOLLET;
                        if(epoll_ctl(epoll_fd, EPOLL_CTL_MOD, connection->connection_fd, event) < 0) {
                            printf("Failed to update event after/while writing data to client: %s\n", strerror(errno));
                            return -1;
                        }

                        continue;
                    }

                }
            }

            if(flags & EPOLLOUT) {
                bytes_written = write_all(connection);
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

                if(bytes_written > 0) {
                    event->events = EPOLLIN | EPOLLET;
                    if(epoll_ctl(epoll_fd, EPOLL_CTL_MOD, connection->connection_fd, event) < 0) {
                        printf("Failed to modify event after writing to client: %s\n", strerror(errno));
                        return -1;
                    }
                    continue;
                }

            }

            if(flags & (EPOLLHUP | EPOLLERR)) {
                if(epoll_ctl(epoll_fd, EPOLL_CTL_DEL, connection->connection_fd, NULL) < 0) {
                    printf("Failed to remove event from event list: %s\n", strerror(errno));
                    return -1;
                }
                
                printf("Client disconnected");
                destroy_connection(connection);
                connection == NULL;
                continue;

            }

        }

    }

    return 0;
}
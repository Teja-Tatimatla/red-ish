#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>

#include "../config.h"

int set_connection_non_blocking(int fd);

int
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

int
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

    flags = fcntl(fd, F_GETFD, 0);
    if(flags == -1) {
        printf("failed to get fd flags: %s\n", strerror(errno));
        return -1;
    }

    status = fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
    if(status == -1) {
        printf("Failed to set close on exec flag on fd: %s\n", strerror(errno));
        return -1;
    }

    return status;
}

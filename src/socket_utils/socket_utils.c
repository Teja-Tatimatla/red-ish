#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <errno.h>

#include "../config.h"
#include "../utils/utils.h"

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

    if(set_fd_non_blocking(server_fd) == -1) {
        printf("Failed to set listening socket as non blocking: %s\n", strerror(errno));
        return -1;
    }

    return server_fd;
}

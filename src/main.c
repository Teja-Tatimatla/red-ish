#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

#define PORT 5656
#define BACKLOG 10

int
main() {
    int server_socket_fd, reuse_val = 1;
    struct sockaddr_in server_socker_addr, client_socket_addr;
    socklen_t client_socket_addr_struct_len;

    setbuf(stdout, NULL);
    setbuf(stderr, NULL);

    printf("Initializing server\n");

    server_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_socket_fd == -1) {
        printf("Error while creating a socket: %s\n", strerror(errno));
        return 1;
    }

    if(setsockopt(server_socket_fd, SOL_SOCKET, SO_REUSEADDR, &reuse_val, sizeof(reuse_val)) == -1) {
        printf("Error while setting socket options: %s\n", strerror(errno));
        return 1;
    }

    server_socker_addr = (struct sockaddr_in){
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr = {htonl(INADDR_ANY)}
    };

    if(bind(server_socket_fd, (struct sockaddr *)&server_socker_addr, sizeof(server_socker_addr)) == -1) {
        printf("Error while binding the socket: %s\n", strerror(errno));
        return 1;
    }

    if(listen(server_socket_fd, BACKLOG) == -1) {
        printf("Error while listening for connection: %s\n", strerror(errno));
        return 1;
    }

    printf("Server listening on port %d...\n", PORT);

    client_socket_addr_struct_len = (socklen_t)sizeof(client_socket_addr);
    if(accept(server_socket_fd, (struct sockaddr *)&client_socket_addr, &client_socket_addr_struct_len) == -1) {
        printf("Failed to accept connection: %s\n", strerror(errno));
        return 1;
    }
    printf("Client connected successfully\n");

    close(server_socket_fd);

    return 0;
}
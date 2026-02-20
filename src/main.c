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
    int server_socket_fd, client_socket_fd, reuse_val = 1;
    struct sockaddr_in server_socket_addr, client_socket_addr;
    socklen_t client_socket_addr_struct_len;
    char client_address_string[INET_ADDRSTRLEN], response[] = "+PONG\\r\\n", request_buff[2048];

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

    server_socket_addr = (struct sockaddr_in){
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr = {htonl(INADDR_ANY)}
    };

    if(bind(server_socket_fd, (struct sockaddr *)&server_socket_addr, sizeof(server_socket_addr)) == -1) {
        printf("Error while binding the socket: %s\n", strerror(errno));
        return 1;
    }

    if(listen(server_socket_fd, BACKLOG) == -1) {
        printf("Error while listening for connection: %s\n", strerror(errno));
        return 1;
    }

    printf("Server listening on port %d...\n", PORT);

    client_socket_addr_struct_len = (socklen_t)sizeof(client_socket_addr);
    client_socket_fd = accept(server_socket_fd, (struct sockaddr *)&client_socket_addr, &client_socket_addr_struct_len);
    if(client_socket_fd == -1) {
        printf("Error while accepting the connection: %s\n", strerror(errno));
        return -1;
    }

    while(1) {
		request_buff[0] = '\0';
		if(recvfrom(client_socket_fd, request_buff, sizeof(request_buff), 0, (struct sockaddr *)&client_socket_addr, &client_socket_addr_struct_len) == -1) {
			printf("Failed to receive data from the client: %s\n", strerror(errno));
			return -1;
		}

		if(strlen(request_buff) > 0) {
			if(send(client_socket_fd, response, strlen(response), 0) == -1) {
				printf("Error while sending a response: %s\n", strerror(errno));
				return 1;
			}
		} else {
			break;
		}
	}
	
    printf("Closing the connection, bye!\n");

    if(close(client_socket_fd) == -1) {
        printf("Error while closing the client socket fd: %s\n", strerror(errno));
        return 1;
    }
    if(close(server_socket_fd) == -1) {
        printf("Error while closing the server socket fd: %s\n", strerror(errno));
        return 1;
    }


    return 0;
}
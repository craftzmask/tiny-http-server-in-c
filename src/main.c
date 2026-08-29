#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

int main() {
	// Disable output buffering
	setbuf(stdout, NULL);
 	setbuf(stderr, NULL);

	struct sockaddr_in client_addr;
	
	const int server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == -1) {
		printf("Socket creation failed: %s...\n", strerror(errno));
		return 1;
	}
	
	// Since the tester restarts your program quite often, setting SO_REUSEADDR
	// ensures that we don't run into 'Address already in use' errors
	const int reuse = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
		printf("SO_REUSEADDR failed: %s \n", strerror(errno));
		return 1;
	}
	
	struct sockaddr_in serv_addr = {
		.sin_family = AF_INET ,
		.sin_port = htons(4221),
		.sin_addr = { htonl(INADDR_ANY) },
	};
	
	if (bind(server_fd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) != 0) {
		printf("Bind failed: %s \n", strerror(errno));
		return 1;
	}
	
	const int connection_backlog = 5;
	if (listen(server_fd, connection_backlog) != 0) {
		printf("Listen failed: %s \n", strerror(errno));
		return 1;
	}
	
	printf("Waiting for a client to connect...\n");
	int client_addr_len = sizeof(client_addr);
	
	const int socket_fd = accept(server_fd, (struct sockaddr *) &client_addr, &client_addr_len);
	printf("Client connected\n");

	char buff[1024];
	char delimiters[] = "\r\n";
	
	read(socket_fd, buff, 1024);
	char *requestLine = strtok(buff, delimiters);

	if (requestLine == NULL) {
		printf("Cannot read request line\n");
		return 1;
	}

	char method[16];
	char path[256];
	char version[16];

	if (sscanf(requestLine, "%15s %255s %15s", method, path, version) != 3) {
		printf("Cannot parse request line\n");
		return 1;
	}

	char* resp = NULL;
	if (strcmp(path, "/") == 0) {
		resp = "HTTP/1.1 200 OK\r\n\r\n";
	} else {
		resp = "HTTP/1.1 404 Not Found\r\n\r\n";
	}

	write(socket_fd, resp, 1024);
	
	close(server_fd);

	return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <ctype.h>

#define SOCKET_PATH "/tmp/uds_socket_30"

int main(void) {
    int server_fd, client_fd;
    struct sockaddr_un addr;
    char buf[1024];
    ssize_t bytes_read;

    unlink(SOCKET_PATH);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); exit(1); }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind"); exit(1);
    }

    if (listen(server_fd, 5) < 0) {
        perror("listen"); exit(1);
    }

    printf("Server listening on %s\n", SOCKET_PATH);

    client_fd = accept(server_fd, NULL, NULL);
    if (client_fd < 0) {
        perror("accept"); exit(1);
    }

    while ((bytes_read = read(client_fd, buf, sizeof(buf))) > 0) {
        for (int i = 0; i < bytes_read; i++) {
            putchar(toupper((unsigned char)buf[i]));
        }
        fflush(stdout);
    }

    close(client_fd);
    close(server_fd);
    unlink(SOCKET_PATH);
    printf("\nServer finished\n");
    return 0;
}
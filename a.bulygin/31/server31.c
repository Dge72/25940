#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>
#include <ctype.h>

#define SOCKET_PATH "/tmp/uds_socket_31"
#define MAX_CLIENTS 10

int main(void) {
    int server_fd, client_fds[MAX_CLIENTS];
    int max_fd, activity, i, new_socket, valread;
    struct sockaddr_un addr;
    char buf[1024];
    fd_set readfds;

    for (i = 0; i < MAX_CLIENTS; i++) client_fds[i] = 0;

    unlink(SOCKET_PATH);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); exit(1); }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind"); exit(1);
    }
    listen(server_fd, 5);
    printf("Server31 listening on %s\n", SOCKET_PATH);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        max_fd = server_fd;

        for (i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_fds[i];
            if (sd > 0) FD_SET(sd, &readfds);
            if (sd > max_fd) max_fd = sd;
        }

        activity = select(max_fd + 1, &readfds, NULL, NULL, NULL);
        if (activity < 0) { perror("select"); break; }

        if (FD_ISSET(server_fd, &readfds)) {
            new_socket = accept(server_fd, NULL, NULL);
            if (new_socket < 0) { perror("accept"); continue; }
            printf("New client connected\n");

            for (i = 0; i < MAX_CLIENTS; i++) {
                if (client_fds[i] == 0) {
                    client_fds[i] = new_socket;
                    break;
                }
            }
        }

        for (i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_fds[i];
            if (sd > 0 && FD_ISSET(sd, &readfds)) {
                valread = read(sd, buf, sizeof(buf));
                if (valread == 0) {
                    close(sd);
                    client_fds[i] = 0;
                    printf("Client disconnected\n");
                } else {
                    for (int j = 0; j < valread; j++) putchar(toupper((unsigned char)buf[j]));
                    fflush(stdout);
                }
            }
        }
    }

    close(server_fd);
    unlink(SOCKET_PATH);
    return 0;
}
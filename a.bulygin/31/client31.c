#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "/tmp/uds_socket_31"

int main(void) {
    int sock_fd;
    struct sockaddr_un addr;
    char buf[256];
    ssize_t n;

    sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd < 0) { perror("socket"); exit(1); }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(sock_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("connect"); exit(1);
    }

    printf("Connected to 31. Enter text (Ctrl+D to finish):\n");
    while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
        if (write(sock_fd, buf, n) != n) {
            perror("write"); break;
        }
    }

    close(sock_fd);
    return 0;
}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>

#define SOCKET_PATH "/tmp/uds_socket_32"

int main(int argc, char *argv[]) {
    int sock_fd;
    struct sockaddr_un addr;

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <char> <count>\n", argv[0]);
        return 1;
    }

    char msg = argv[1][0];
    int count = atoi(argv[2]);

    srand(time(NULL) ^ getpid());

    sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd < 0) { perror("socket"); exit(1); }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(sock_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("connect"); exit(1);
    }

    for (int i = 0; i < count; i++) {
        // Отправляем ровно 1 символ
        if (write(sock_fd, &msg, 1) < 0) break;
        
        // РАНДОМНАЯ ЗАДЕРЖКА от 1 до 20 мс
        usleep(1000 + (rand() % 19000)); 
    }

    close(sock_fd);
    return 0;
}
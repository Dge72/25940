#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>
#include <ctype.h>
#include <signal.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/file.h>
#include <time.h>

#define SOCKET_PATH "/tmp/uds_socket_32"
#define MAX_CLIENTS 10

int client_fds[MAX_CLIENTS];
volatile sig_atomic_t io_pending = 0;
volatile sig_atomic_t stop_server = 0;

void sigio_handler(int sig) { (void)sig; io_pending = 1; }
void sigterm_handler(int sig) { (void)sig; stop_server = 1; }

void print_time_diff(struct timespec *start, struct timespec *end) {
    double elapsed = (end->tv_sec - start->tv_sec) + (end->tv_nsec - start->tv_nsec) / 1e9;
    printf("\n[Время работы: %.2f сек]\n", elapsed);
}

void run_server(int async_mode) {
    int server_fd, i, max_fd;
    struct sockaddr_un addr;
    struct sigaction sa, sa_term;
    char buf[16]; 
    struct timespec start_time, end_time;
    fd_set readfds;

    clock_gettime(CLOCK_MONOTONIC, &start_time);

    for (i = 0; i < MAX_CLIENTS; i++) client_fds[i] = 0;
    unlink(SOCKET_PATH);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); exit(1); }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) { perror("bind"); exit(1); }
    if (listen(server_fd, 5) < 0) { perror("listen"); exit(1); }
    
    memset(&sa_term, 0, sizeof(sa_term));
    sa_term.sa_handler = sigterm_handler;
    sigemptyset(&sa_term.sa_mask);
    sigaction(SIGTERM, &sa_term, NULL);
    sigaction(SIGINT, &sa_term, NULL);

    if (async_mode) {
        printf("Server (ASYNC) listening...\nВывод: ");
        memset(&sa, 0, sizeof(sa));
        sa.sa_handler = sigio_handler;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = 0;
        sigaction(SIGIO, &sa, NULL);

        fcntl(server_fd, F_SETOWN, getpid());
        int flags = fcntl(server_fd, F_GETFL);
        fcntl(server_fd, F_SETFL, flags | FASYNC | O_NONBLOCK);
    } else {
        printf("Server (SYNC) listening...\nВывод: ");
        fcntl(server_fd, F_SETFL, O_NONBLOCK);
    }

    while (!stop_server) {
        if (!async_mode) {
            FD_ZERO(&readfds);
            FD_SET(server_fd, &readfds);
            max_fd = server_fd;

            for (i = 0; i < MAX_CLIENTS; i++) {
                if (client_fds[i] > 0) FD_SET(client_fds[i], &readfds);
                if (client_fds[i] > max_fd) max_fd = client_fds[i];
            }

            struct timeval tv = {0, 100000};
            int activity = select(max_fd + 1, &readfds, NULL, NULL, &tv);
            
            if (activity < 0 && errno != EINTR) { perror("select"); break; }
            if (activity <= 0) continue;

            if (FD_ISSET(server_fd, &readfds)) {
                int new_socket = accept(server_fd, NULL, NULL);
                if (new_socket >= 0) {
                    for (i = 0; i < MAX_CLIENTS; i++) {
                        if (client_fds[i] == 0) { client_fds[i] = new_socket; break; }
                    }
                }
            }

            for (i = 0; i < MAX_CLIENTS; i++) {
                int sd = client_fds[i];
                if (sd > 0 && FD_ISSET(sd, &readfds)) {
                    ssize_t valread = read(sd, buf, sizeof(buf) - 1);
                    if (valread == 0) {
                        close(sd); client_fds[i] = 0; 
                    } else if (valread > 0) {
                        for (int j = 0; j < valread; j++) putchar(toupper((unsigned char)buf[j]));
                        fflush(stdout);
                    }
                }
            }
        } else {
            if (!io_pending) { pause(); continue; }
            io_pending = 0;

            int new_socket = accept(server_fd, NULL, NULL);
            if (new_socket >= 0) {
                for (i = 0; i < MAX_CLIENTS; i++) {
                    if (client_fds[i] == 0) {
                        client_fds[i] = new_socket;
                        fcntl(new_socket, F_SETOWN, getpid());
                        int flags = fcntl(new_socket, F_GETFL);
                        fcntl(new_socket, F_SETFL, flags | FASYNC | O_NONBLOCK);
                        break;
                    }
                }
            }

            for (i = 0; i < MAX_CLIENTS; i++) {
                int sd = client_fds[i];
                if (sd > 0) {
                    ssize_t valread = read(sd, buf, sizeof(buf) - 1);
                    if (valread == 0) {
                        close(sd); client_fds[i] = 0; 
                    } else if (valread > 0) {
                        for (int j = 0; j < valread; j++) putchar(toupper((unsigned char)buf[j]));
                        fflush(stdout);
                    }
                }
            }
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &end_time);
    printf("\nServer shutting down...");
    print_time_diff(&start_time, &end_time);

    close(server_fd);
    unlink(SOCKET_PATH);
}

int main(int argc, char *argv[]) {
    int async_mode = 1; 
    if (argc > 1 && strcmp(argv[1], "sync") == 0) async_mode = 0;
    run_server(async_mode);
    return 0;
}
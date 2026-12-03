#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <errno.h>

static volatile sig_atomic_t sigint_count = 0;

// Обработчик для SIGINT (Ctrl+C)
void handle_sigint(int sig) {
    (void)sig;
    sigint_count++;
    
    // Издаем звуковой сигнал (символ BEL, ASCII 7)
    const char bell = '\a';
    write(STDOUT_FILENO, &bell, 1);
    
    // Чтобы терминал не "завис", выводим приглашение или просто переходим на новую строку
    // (по желанию, чтобы ввод продолжался с новой строки)
    const char newline = '\n';
    write(STDOUT_FILENO, &newline, 1);
}

// Обработчик для SIGQUIT (Ctrl+\)
void handle_sigquit(int sig) {
    (void)sig;
    
    char buf[128];
    int len = snprintf(buf, sizeof(buf), "\nSIGQUIT received. Total SIGINTs: %d\n", (int)sigint_count);
    if (len > 0) {
        write(STDOUT_FILENO, buf, len);
    }
    
    _exit(0); // Завершаем программу с успешным кодом
}

int main(void) {
    struct sigaction sa_int, sa_quit;

    // Настраиваем SIGINT
    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    // ВАЖНО: без SA_RESTART, чтобы системный вызов read прерывался сигналом
    sa_int.sa_flags = 0;
    
    if (sigaction(SIGINT, &sa_int, NULL) < 0) {
        perror("sigaction SIGINT");
        return 1;
    }

    // Настраиваем SIGQUIT
    memset(&sa_quit, 0, sizeof(sa_quit));
    sa_quit.sa_handler = handle_sigquit;
    sigemptyset(&sa_quit.sa_mask);
    sa_quit.sa_flags = 0;

    if (sigaction(SIGQUIT, &sa_quit, NULL) < 0) {
        perror("sigaction SIGQUIT");
        return 1;
    }

    printf("Program started. Press Ctrl+C for beep, Ctrl+\\ to quit.\n");

    // Бесконечный цикл
    while (1) {
        char c;
        // Если сигнал прерывает read, он возвращает -1 с errno == EINTR.
        // Мы просто продолжаем цикл.
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n < 0) {
            if (errno == EINTR) {
                continue; // Прерваны сигналом, просто продолжаем ждать ввода
            } else {
                perror("read");
                break;
            }
        } else if (n == 0) {
            // EOF (Ctrl+D)
            break;
        }
        
        // Если пользователь ввел обычный символ, просто игнорируем его
        // (в задаче не сказано его выводить, но можно добавить echo, если нужно)
    }

    return 0;
}
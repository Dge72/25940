#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <ctype.h>

int main(void) {
    int fd[2];
    pid_t pid;

    if (pipe(fd) < 0) {
        perror("pipe");
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        // --- ДОЧЕРНИЙ ПРОЦЕСС (Читатель) ---
        close(fd[1]); // Закрываем запись, мы только читаем

        char c;
        ssize_t n;
        // Читаем побайтово. Как только родитель закроет свой конец для записи,
        // read вернет 0, и цикл завершится.
        while ((n = read(fd[0], &c, 1)) > 0) {
            // toupper переводит символ в верхний регистр
            putchar(toupper((unsigned char)c));
            fflush(stdout); // Чтобы символы появлялись сразу, а не копились в буфере
        }

        if (n < 0) {
            perror("read");
        }

        close(fd[0]);
        _exit(0);
    } else {
        // --- РОДИТЕЛЬСКИЙ ПРОЦЕСС (Писатель) ---
        close(fd[0]); // Закрываем чтение, мы только пишем

        char buf[256];
        ssize_t n;

        // Читаем с клавиатуры и пишем в канал
        while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
            if (write(fd[1], buf, n) != n) {
                perror("write");
                break;
            }
        }

        // Обязательно закрываем канал для записи!
        // Если этого не сделать, дочерний процесс будет вечно висеть в read(), 
        // так как ядро будет думать, что данные могут появиться.
        close(fd[1]);
        
        wait(NULL); // Ждем завершения ребенка
    }

    return 0;
}
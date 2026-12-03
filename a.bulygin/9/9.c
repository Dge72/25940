#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        return 1;
    }

    printf("--- Часть 1: Параллельное выполнение ---\n");
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        // Дочерний процесс
        execlp("cat", "cat", argv[1], (char *)NULL);
        // Если execlp вернул управление, значит произошла ошибка
        perror("execlp");
        _exit(127);
    } else {
        // Родительский процесс
        printf("Родитель: начал работу (пока cat выводит файл)\n");
        // Задержка, чтобы дать cat шанс начать вывод (для наглядности)
        usleep(100000); 
        printf("Родитель: закончил работу\n");

        // Ждем завершения ребенка
        waitpid(pid, NULL, 0);
    }

    printf("\n--- Часть 2: Ожидание завершения ---\n");
    pid = fork();

    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        execlp("cat", "cat", argv[1], (char *)NULL);
        perror("execlp");
        _exit(127);
    } else {
        printf("Родитель: начал работу\n");
        // Родитель ждет завершения дочернего процесса перед выводом
        waitpid(pid, NULL, 0);
        printf("Родитель: эта строка выводится ПОСЛЕ завершения cat\n");
    }

    return 0;
}

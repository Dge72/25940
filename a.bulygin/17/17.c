#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <string.h>

#define MAX_LINE 40
#define ERASE 127
#define KILL 21
#define CTRL_W 23
#define CTRL_D 4
#define CTRL_G 7

// Функция для безопасной записи в stdout (избегаем проблем с printf в нестандартном режиме)
void print_bytes(const char *s, int len) {
    write(STDOUT_FILENO, s, len);
}

void print_char(char c) {
    write(STDOUT_FILENO, &c, 1);
}

int main(void) {
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    
    // 1. Выключаем эхо и каноническую обработку
    newt.c_lflag &= ~(ICANON | ECHO); 
    newt.c_cc[VMIN] = 1;
    newt.c_cc[VTIME] = 0;
    
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    char line[MAX_LINE + 1];
    int len = 0;
    char ch;

    while (read(STDIN_FILENO, &ch, 1) == 1) {
        // Обработка Escape-последовательностей (стрелки, F-клавиши)
        if (ch == '\x1b') {
            char seq[2];
            // Читаем остаток последовательности, чтобы не засорять буфер
            if (read(STDIN_FILENO, &seq[0], 1) == 1) {
                if (seq[0] == '[' || seq[0] == 'O') {
                    read(STDIN_FILENO, &seq[1], 1);
                }
            }
            // Правило 6: непечатаемые символы издают писк (стрелка - непечатаемый)
            print_char(CTRL_G);
            continue;
        }

        // Правило 5: CTRL-D завершает, если курсор в начале
        if (ch == CTRL_D) {
            if (len == 0) break;
            // Если не в начале - игнорируем (или можно пищать, но по ТЗ просто завершает только в начале)
            continue;
        }

        // Правило 2: ERASE стирает последний символ
        if (ch == ERASE || ch == 8) {
            if (len > 0) {
                len--;
                print_bytes("\b \b", 3);
            }
            continue;
        }

        // Правило 3: KILL стирает все символы
        if (ch == KILL) {
            while (len > 0) {
                len--;
                print_bytes("\b \b", 3);
            }
            continue;
        }

        // Правило 4: CTRL-W стирает последнее слово со всеми пробелами
        if (ch == CTRL_W) {
            while (len > 0 && line[len - 1] == ' ') {
                len--;
                print_bytes("\b \b", 3);
            }
            while (len > 0 && line[len - 1] != ' ') {
                len--;
                print_bytes("\b \b", 3);
            }
            continue;
        }

        // Правило 6: остальные непечатаемые символы
        if (!isprint((unsigned char)ch)) {
            print_char(CTRL_G);
            continue;
        }

        // --- Правило 7: Логика 40 столбцов ---
        if (ch != ' ') {
            int word_start = len;
            while (word_start > 0 && line[word_start - 1] != ' ') {
                word_start--;
            }
            int word_len = len - word_start;

            // Если добавление символа заставит слово пересечь 40-й столбец
            if (word_start > 0 && (word_start + word_len + 1 > MAX_LINE)) {
                // Стираем текущее слово с экрана
                for (int i = 0; i < word_len; i++) {
                    print_bytes("\b \b", 3);
                }
                
                // В буфере обрезаем до начала слова и убираем пробелы перед ним
                len = word_start;
                while (len > 0 && line[len - 1] == ' ') {
                    len--;
                }
                
                // Переходим на новую строку
                print_char('\n');
                
                // Копируем слово в начало новой строки
                for (int i = 0; i < word_len; i++) {
                    line[i] = line[word_start + i];
                }
                len = word_len;
            } 
            else if (word_start == 0 && len == MAX_LINE) {
                // Слово целиком занимает 40 символов. Новый символ не влезет.
                print_char(CTRL_G);
                continue;
            }
        } else {
            // Если это пробел и мы на границе
            if (len == MAX_LINE) {
                print_char('\n');
                len = 0;
            }
        }

        // Правило 1: Символ появляется немедленно
        line[len++] = ch;
        print_char(ch);
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    print_char('\n');
    return 0;
}
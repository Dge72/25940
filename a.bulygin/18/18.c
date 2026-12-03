#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <errno.h>
#include <libgen.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <file1> [file2 ...]\n", argv[0]);
        return 1;
    }

    // Находим максимальную длину имени пользователя и группы для красивого выравнивания
    size_t max_user_len = 0;
    size_t max_group_len = 0;

    for (int i = 1; i < argc; i++) {
        struct stat st;
        if (stat(argv[i], &st) == 0) {
            struct passwd *pw = getpwuid(st.st_uid);
            struct group *gr = getgrgid(st.st_gid);
            
            if (pw) {
                size_t len = strlen(pw->pw_name);
                if (len > max_user_len) max_user_len = len;
            }
            if (gr) {
                size_t len = strlen(gr->gr_name);
                if (len > max_group_len) max_group_len = len;
            }
        }
    }
    
    if (max_user_len == 0) max_user_len = 1;
    if (max_group_len == 0) max_group_len = 1;

    for (int i = 1; i < argc; i++) {
        struct stat st;

        // Используем lstat, чтобы не разыменовывать симлинки (как в ls -l)
        if (lstat(argv[i], &st) < 0) {
            fprintf(stderr, "%s: %s\n", argv[i], strerror(errno));
            continue;
        }

        char type_char = '?';
        if (S_ISDIR(st.st_mode)) type_char = 'd';
        else if (S_ISREG(st.st_mode)) type_char = '-';

        char perms[10];
        
        // Права владельца
        perms[0] = (st.st_mode & S_IRUSR) ? 'r' : '-';
        perms[1] = (st.st_mode & S_IWUSR) ? 'w' : '-';
        perms[2] = (st.st_mode & S_IXUSR) ? 'x' : '-';
        
        // Права группы
        perms[3] = (st.st_mode & S_IRGRP) ? 'r' : '-';
        perms[4] = (st.st_mode & S_IWGRP) ? 'w' : '-';
        perms[5] = (st.st_mode & S_IXGRP) ? 'x' : '-';
        
        // Права остальных
        perms[6] = (st.st_mode & S_IROTH) ? 'r' : '-';
        perms[7] = (st.st_mode & S_IWOTH) ? 'w' : '-';
        perms[8] = (st.st_mode & S_IXOTH) ? 'x' : '-';
        perms[9] = '\0';

        // Количество связей
        nlink_t links = st.st_nlink;

        // Владелец и группа
        struct passwd *pw = getpwuid(st.st_uid);
        struct group *gr = getgrgid(st.st_gid);
        char *user = pw ? pw->pw_name : "unknown";
        char *group = gr ? gr->gr_name : "unknown";

        // Размер (только для обычных файлов)
        char size_str[32] = "";
        if (S_ISREG(st.st_mode)) {
            snprintf(size_str, sizeof(size_str), "%lld", (long long)st.st_size);
        }

        // Дата модификации (mtime)
        char time_buf[64];
        struct tm *tm_info = localtime(&st.st_mtime);
        // Формат: "Mon DD HH:MM" (как у обычного ls)
        strftime(time_buf, sizeof(time_buf), "%b %e %H:%M", tm_info);

        // Имя файла (только базовое имя, без пути)
        char *path_copy = strdup(argv[i]);
        char *base_name = basename(path_copy);

        // Вывод с выравниванием (используем %-*s для динамической ширины)
        printf("%c%s %3llu %-*s %-*s %8s %s %s\n",
               type_char,
               perms,
               (unsigned long long)links,
               (int)max_user_len, user,
               (int)max_group_len, group,
               size_str,
               time_buf,
               base_name);

        free(path_copy);
    }

    return 0;
}
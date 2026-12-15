#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/wait.h>

int main() {
    int pipefd[2];

    if (pipe(pipefd) == -1) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        close(pipefd[1]);

        printf("[CHILD] Запущен. Ожидаю данные от родителя...\n");
        fflush(stdout);

        char buffer[256];
        ssize_t bytes_read;

        while ((bytes_read = read(pipefd[0], buffer, sizeof(buffer))) > 0) {
            for (ssize_t i = 0; i < bytes_read; i++) {
                buffer[i] = (char)toupper((unsigned char)buffer[i]);
            }

            printf("[CHILD] Получено и преобразовано: ");
            write(STDOUT_FILENO, buffer, bytes_read);
            fflush(stdout);
        }

        if (bytes_read == -1) {
            perror("read");
        }

        close(pipefd[0]);

        exit(EXIT_SUCCESS);
    } else {
        close(pipefd[0]);

        printf("[PARENT] Связь через канал установлена!\n");
        printf("[PARENT] Введите текст (пустая строка или Ctrl+D — выход):\n\n");
        fflush(stdout);

        char buffer[256];

        while (1) {
            printf("> ");
            fflush(stdout);

            if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
                break;
            }

            if (buffer[0] == '\n') {
                printf("[PARENT] Пустая строка — завершаю ввод.\n");
                break;
            }

            size_t len = strlen(buffer);
            size_t written = 0;

            while (written < len) {
                ssize_t result = write(pipefd[1], buffer + written, len - written);

                if (result == -1) {
                    perror("write");
                    break;
                }

                written += result;
            }

            if (written < len) {
                break;
            }
        }

        close(pipefd[1]);

        wait(NULL);

        printf("[PARENT] Потомок завершился. Родитель тоже завершает работу.\n");
    }

    return EXIT_SUCCESS;
}


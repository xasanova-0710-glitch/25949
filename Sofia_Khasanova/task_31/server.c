
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>

#define SOCKET_PATH "./socket"
#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024

volatile sig_atomic_t running = 1;

void handle_sigint(int sig)
{
    (void)sig;
    running = 0;
}

int main(void)
{
    int server_fd;
    struct sockaddr_un addr;

    struct pollfd fds[MAX_CLIENTS + 1];

    signal(SIGINT, handle_sigint);

    unlink(SOCKET_PATH);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        close(server_fd);
        unlink(SOCKET_PATH);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, MAX_CLIENTS) == -1) {
        perror("listen");
        close(server_fd);
        unlink(SOCKET_PATH);
        return EXIT_FAILURE;
    }

    for (int i = 0; i <= MAX_CLIENTS; i++) {
        fds[i].fd = -1;
        fds[i].events = POLLIN;
        fds[i].revents = 0;
    }

    fds[0].fd = server_fd;

    nfds_t nfds = 1;
    int client_count = 0;

    printf("[СЕРВЕР] Запущен. Ожидание подключений на %s...\n",
           SOCKET_PATH);
    printf("[СЕРВЕР] Нажмите Ctrl+C для остановки.\n");

    while (running) {

        int result = poll(fds, nfds, 1000);

        if (result == -1) {
            if (errno == EINTR) {
                continue;
            }

            perror("poll");
            break;
        }

        if (result == 0) {
            continue;
        }

        for (nfds_t i = 0; i < nfds; i++) {

            if (fds[i].fd == -1) {
                continue;
            }

            if (fds[i].revents & (POLLERR | POLLNVAL)) {

                if (i == 0) {
                    fprintf(stderr, "[СЕРВЕР] Ошибка слушающего сокета.\n");
                    running = 0;
                    break;
                }

                printf("[СЕРВЕР] Клиент %d отключен из-за ошибки.\n",
                       fds[i].fd);

                close(fds[i].fd);
                fds[i].fd = -1;
                client_count--;

                continue;
            }

            if (fds[i].revents & POLLIN) {

                if (i == 0) {

                    int client_fd = accept(server_fd, NULL, NULL);

                    if (client_fd == -1) {
                        if (errno == EINTR) {
                            continue;
                        }

                        perror("accept");
                        continue;
                    }

                    int slot = -1;

                    for (int j = 1; j <= MAX_CLIENTS; j++) {
                        if (fds[j].fd == -1) {
                            slot = j;
                            break;
                        }
                    }

                    if (slot == -1) {
                        printf("[СЕРВЕР] Достигнут лимит клиентов.\n");
                        close(client_fd);
                        continue;
                    }

                    fds[slot].fd = client_fd;
                    fds[slot].events = POLLIN;
                    fds[slot].revents = 0;

                    if ((nfds_t)(slot + 1) > nfds) {
                        nfds = slot + 1;
                    }

                    client_count++;

                    printf("[СЕРВЕР] Новый клиент подключен (fd=%d). Всего: %d\n",
                           client_fd, client_count);

                } else {

                    char buffer[BUFFER_SIZE];

                    ssize_t bytes_read = read(
                        fds[i].fd,
                        buffer,
                        sizeof(buffer) - 1
                    );

                    if (bytes_read > 0) {

                        buffer[bytes_read] = '\0';

                        for (ssize_t j = 0; j < bytes_read; j++) {
                            buffer[j] = (char)toupper(
                                (unsigned char)buffer[j]
                            );
                        }

                        printf("[Клиент %d]: %s",
                               fds[i].fd, buffer);

                        fflush(stdout);

                    } else if (bytes_read == 0) {

                        printf("[СЕРВЕР] Клиент %d отключился.\n",
                               fds[i].fd);

                        close(fds[i].fd);
                        fds[i].fd = -1;
                        client_count--;

                        printf("[СЕРВЕР] Осталось клиентов: %d\n",
                               client_count);

                        while (nfds > 1 && fds[nfds - 1].fd == -1) {
                            nfds--;
                        }

                    } else {

                        if (errno == EINTR) {
                            continue;
                        }

                        perror("read");

                        close(fds[i].fd);
                        fds[i].fd = -1;
                        client_count--;

                        while (nfds > 1 && fds[nfds - 1].fd == -1) {
                            nfds--;
                        }
                    }
                }
            }

            if (i > 0 && (fds[i].revents & POLLHUP)) {

                if (fds[i].fd != -1) {
                    printf("[СЕРВЕР] Клиент %d отключился.\n",
                           fds[i].fd);

                    close(fds[i].fd);
                    fds[i].fd = -1;
                    client_count--;

                    printf("[СЕРВЕР] Осталось клиентов: %d\n",
                           client_count);

                    while (nfds > 1 && fds[nfds - 1].fd == -1) {
                        nfds--;
                    }
                }
            }
        }
    }

    printf("\n[СЕРВЕР] Завершение работы...\n");

    for (nfds_t i = 0; i < nfds; i++) {
        if (fds[i].fd != -1) {
            close(fds[i].fd);
        }
    }

    close(server_fd);
    unlink(SOCKET_PATH);

    printf("[СЕРВЕР] Все соединения закрыты.\n");

    return EXIT_SUCCESS;
}


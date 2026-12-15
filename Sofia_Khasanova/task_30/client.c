
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>
#include <signal.h>

#define SOCKET_PATH "./socket"

int write_all(int fd, const char *buffer, size_t length)
{
    size_t total = 0;

    while (total < length) {
        ssize_t written = write(fd, buffer + total, length - total);

        if (written == -1) {
            if (errno == EINTR) {
                continue;
            }

            return -1;
        }

        if (written == 0) {
            return -1;
        }

        total += (size_t)written;
    }

    return 0;
}

int main(void)
{
    int sock_fd;
    struct sockaddr_un address;

    const char *messages[] = {
        "Hello World!\n",
        "This is a Test Message!!!\n",
        "Unix domain sockets are awesome.\n"
    };

    size_t count = sizeof(messages) / sizeof(messages[0]);

    signal(SIGPIPE, SIG_IGN);

    sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    strncpy(address.sun_path, SOCKET_PATH, sizeof(address.sun_path) - 1);

    if (connect(sock_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("connect");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    printf("Подключено к серверу. Отправка сообщений...\n");

    for (size_t i = 0; i < count; i++) {
        printf("[CLIENT] Отправляю: %s", messages[i]);
        fflush(stdout);

        if (write_all(sock_fd, messages[i], strlen(messages[i])) == -1) {
            perror("write");
            close(sock_fd);
            return EXIT_FAILURE;
        }
    }

    printf("[CLIENT] Все сообщения отправлены. Закрытие соединения...\n");

    close(sock_fd);

    return EXIT_SUCCESS;
}


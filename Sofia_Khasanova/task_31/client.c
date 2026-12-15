
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>

#define SOCKET_PATH "./socket"

int main(int argc, char *argv[])
{
    int sock_fd;
    struct sockaddr_un addr;

    const char *name = (argc > 1) ? argv[1] : "CLIENT";

    sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (sock_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("connect");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    printf("[%s] Подключен к серверу!\n", name);

    const char *messages[] = {
        "Hello from client!\n",
        "This is a test message.\n",
        "Unix domain sockets are working!\n"
    };

    size_t count = sizeof(messages) / sizeof(messages[0]);

    for (size_t i = 0; i < count; i++) {

        char buffer[256];

        snprintf(buffer, sizeof(buffer), "[%s] %s",
                 name, messages[i]);

        size_t length = strlen(buffer);
        size_t sent = 0;

        while (sent < length) {
            ssize_t result = write(
                sock_fd,
                buffer + sent,
                length - sent
            );

            if (result == -1) {
                if (errno == EINTR) {
                    continue;
                }

                perror("write");
                close(sock_fd);
                return EXIT_FAILURE;
            }

            sent += (size_t)result;
        }

        sleep(2);
    }

    printf("[%s] Отправка завершена. Отключение...\n", name);

    close(sock_fd);

    return EXIT_SUCCESS;
}


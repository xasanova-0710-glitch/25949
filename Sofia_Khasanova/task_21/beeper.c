#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <termios.h>

volatile sig_atomic_t beep_count = 0;

void sigint_handler(int sig)
{
    write(STDOUT_FILENO, "\a", 1);
    beep_count++;
}

void sigquit_handler(int sig)
{
    char buffer[100];

    int len = snprintf(buffer, sizeof(buffer),
                       "\nВсего прозвучало сигналов: %d\n"
                       "Программа завершена по SIGQUIT\n",
                       beep_count);

    write(STDOUT_FILENO, buffer, len);
    _exit(EXIT_SUCCESS);
}

int main(void)
{
    struct termios terminal;
    tcgetattr(STDIN_FILENO, &terminal);
    terminal.c_lflag &= ~ECHOCTL;
    tcsetattr(STDIN_FILENO, TCSANOW, &terminal);
    struct sigaction sa_int;
    struct sigaction sa_quit;

    sa_int.sa_handler = sigint_handler;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;

    sigaction(SIGINT, &sa_int, NULL);

    sa_quit.sa_handler = sigquit_handler;
    sigemptyset(&sa_quit.sa_mask);
    sa_quit.sa_flags = 0;

    sigaction(SIGQUIT, &sa_quit, NULL);

    printf("Пищалка запущена!\n");
    printf("Нажмите Ctrl+C — будет звуковой сигнал\n");
    printf("Нажмите Ctrl+\\ — программа завершится с подсчетом сигналов\n");
    printf("Ожидаю сигналов...\n");
    fflush(stdout);

    while (1)
    {
        pause();
    }

    return 0;
}


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>

#define MAX_LINE 4096
#define LINE_WIDTH 40

char buffer[MAX_LINE + 1];
int pos = 0; //количество введеных символов

struct termios orig_termios; //структура, где хранятся настройки терминала, здесь первоначальные
int raw_mode_enabled = 0; //обычный режим, флаг
int rendered_rows = 0;

void enable_raw_mode(void) {
    tcgetattr(STDIN_FILENO, &orig_termios); //получение первоначальных настроек

    struct termios raw = orig_termios; //копия настроек

    raw.c_lflag &= ~(ECHO|ICANON|IEXTEN); //отключение стандартной обработки, автомат отображение введеных символов, канонический режим(ввод передается построчно), доп обработка спец символов

    raw.c_cc[VMIN] = 1; //мин количество байтов для завершения чтения
    raw.c_cc[VTIME] = 0; //время ожидания при чтении

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw); //применяем новые настройки 

    raw_mode_enabled = 1; //спец режим включен
}

void disable_raw_mode(void) {
    if (raw_mode_enabled) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios); //если включен - восстановление 
        raw_mode_enabled = 0;
    }
}

void write_all(const char *text, size_t len) {
    while (len > 0) {
        ssize_t written = write(STDOUT_FILENO, text, len); //запись в терминал, адрес данных, которые нужно вывести, количество байтов для вывода

        if (written <= 0) {
            return;
        }

        text += written; //перемещаем указатель вперед на количество успешно записанных байтов
        len -= written;
    }
}

void redraw(void) { //каждый раз, когда меняем содержимое буфера, просто заново отображаем текст при каком-либо изменении
    char display[MAX_LINE * 2]; //массив для текста , с запасом для символов переноса
    size_t len = 0; //колво символов уже записанных в display

    int col = 0;
    int rows = 0;
    int i = 0;

    while (i < pos) {
        if (buffer[i] == ' ') {  //обрабатывается последовательность проблеов
            while (i < pos && buffer[i] == ' ') { 
                if (col >= LINE_WIDTH) { //достигли ли 40 столбца
                    display[len++] = '\n'; //символ переноса строки
                    rows++; //увелич количество экраннных строк
                    col = 0;
                }

                display[len++] = ' ';
                col++;
                i++;
            }
        } else {
            int start = i;

            while (i < pos && buffer[i] != ' ') {
                i++;
            }

            int word_len = i - start; //длина слова

            if (col > 0 && col + word_len > LINE_WIDTH) { //если уже есть символы и не помещается, перенос строки
                display[len++] = '\n';
                rows++;
                col = 0;
            }

            memcpy(display + len, buffer + start, word_len); //копируем слово, куда, начало слова, длина слова

            len += word_len;
            col += word_len;
        }
    }

    if (rendered_rows > 0) { //количество до строк, которые занимал предыдущий текст
        char seq[32]; //массив для хранения управляющей последовательности терминала

        snprintf(seq, sizeof(seq), "\033[%dA", rendered_rows); //перемещение курсора вверх
        write_all(seq, strlen(seq)); //выводим управляющую последовательность в терминал
    }

    write_all("\r", 1); //курсор в начало строки

    for (int j = 0; j <= rendered_rows; j++) { //очищаем строки
        write_all("\033[2K", 4); //очищаем текущую строку

        if (j < rendered_rows) { //проверяем есть ли еще строки для очистки
            write_all("\033[1B\r", 5); //перемещение курсора на одну строку вниз, перемещение в первый столбец
        }
    }

    if (rendered_rows > 0) { //возвращаемся к началу области отображения
        char seq[32];

        snprintf(seq, sizeof(seq), "\033[%dA", rendered_rows);
        write_all(seq, strlen(seq));
    }

    write_all("\r", 1); //в начало строки
    write_all(display, len); //выводим текст

    rendered_rows = rows; //запоминаем количество строк (для следующего вызова)
}

int main(void) {
    if (atexit(disable_raw_mode) != 0) {
        fprintf(stderr, "Cannot register exit handler\n");
        return 1;
    } //вызывает функцию при нормальном завершении программы

    enable_raw_mode();

    unsigned char c;

    while (1) {
        if (read(STDIN_FILENO, &c, 1) != 1) {
            break;
        }

        if (c == 4 && pos == 0) { //равен ли символ числу 4 (в ascii управляющий символ, который отправляется сочетанием ctrl + d)
            break;
        }

        if (c == '\n' || c == '\r') { //если enter
            write_all("\n", 1); //выводим перевод строки
            pos = 0; //так как новая строка
            rendered_rows = 0; //сбрасываем колво строк предыдущего отображентя
            continue;
        }

        if (c == orig_termios.c_cc[VERASE]) { //erase, если совпадает с клавишей удаления последнего символа
            if (pos > 0) {
                pos--;
                redraw(); //чтобы заново отобразить оставшийся текст и очистить старое отображение
            }
            continue;
        }

        if (c == orig_termios.c_cc[VKILL]) { //команда удаления всей текущей строки
            pos = 0;
            redraw();
            continue;
        }

        if (c == 23) { //Ctrl + W, удаляет последнее слово вместе с пробелами, которые после него
            while (pos > 0 && buffer[pos - 1] == ' ') {
                pos--;
            }

            while (pos > 0 && buffer[pos - 1] != ' ') {
                pos--;
            }

            redraw();
            continue;
        }

        if (isprint(c)) { //является ли смивол печатаемым 
            if (pos < MAX_LINE - 1) { //есть ли место в массиве
                buffer[pos++] = c; //записываем символ в массив
                buffer[pos] = '\0'; //нулевой символ в конце строки
                redraw();
            } else {
                write_all("\a", 1); //если нет места, то звук сигнал
            }
            continue;
        }

        write_all("\a", 1);  //если ввел вообще не то
    }

    return 0;
}

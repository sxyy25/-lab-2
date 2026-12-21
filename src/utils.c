#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "utils.h"

void clear_input(void)
{
    int c;

    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

int read_int_safe(const char *prompt, int min, int max)
{
    int value = 0;
    int ok = 0;
    int res;

    while (!ok) {
        printf("%s", prompt);
        res = scanf("%d", &value);
        if (res == EOF) {
            printf("Поток ввода закрыт, беру минимальное значение.\n");
            return min;
        }
        if (res == 1 && value >= min && value <= max) {
            ok = 1;
        } else {
            printf("Ошибка: введите число от %d до %d!\n", min, max);
            clear_input();
        }
    }
    clear_input();
    return value;
}

void read_line_safe(const char *prompt, char *buffer, int size)
{
    int i = 0;
    int c;

    printf("%s", prompt);
    while ((c = getchar()) != '\n' && c != EOF) {
        if (i < size - 1) {
            buffer[i] = (char)c;
            i++;
        }
    }
    buffer[i] = '\0';

    /* ввод закрыт совсем (Ctrl+D / Ctrl+Z) - аккуратно выходим */
    if (i == 0 && c == EOF) {
        printf("Ввод закрыт. Завершение программы.\n");
        exit(0);
    }

    if (i == 0)
        strcpy(buffer, "Безымянный");
}

char read_char_safe(const char *prompt)
{
    char buf[32];

    read_line_safe(prompt, buf, sizeof(buf));
    return (char)tolower((unsigned char)buf[0]);
}

int ask_yes_no(const char *prompt)
{
    char buf[16];

    read_line_safe(prompt, buf, sizeof(buf));
    if (buf[0] == 'y' || buf[0] == 'Y' || buf[0] == '1')
        return 1;
    return 0;
}

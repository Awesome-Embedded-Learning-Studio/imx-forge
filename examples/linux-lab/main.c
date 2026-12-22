#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "light.h"

/* 输入只接受十进制数字，-1 表示无效，零仍是有效读数。 */
static int parse_count(const char *text)
{
    if (*text == '\0')
        return -1;

    int value = 0;
    for (; *text != '\0'; ++text) {
        if (*text < '0' || *text > '9')
            return -1;
        value = value * 10 + (*text - '0');
        if (value > 65535)
            return -1;
    }
    return value;
}

int main(int argc, char **argv)
{
    int threshold = argc == 2 ? parse_count(argv[1]) : 100;
    if (argc > 2 || threshold < 0) {
        fprintf(stderr, "usage: %s [threshold: 0..65535]\n", argv[0]);
        return 2;
    }

    char *line = NULL;
    size_t capacity = 0, number = 0;
    ssize_t length;
    while ((length = getline(&line, &capacity, stdin)) >= 0) {
        ++number;
        if (length && line[length - 1] == '\n')
            line[--length] = '\0';
        if (length && line[length - 1] == '\r')
            line[--length] = '\0';

        int value = strlen(line) == (size_t)length ? parse_count(line) : -1;
        if (value < 0) {
            fprintf(stderr, "line %zu: expected 0..65535\n", number);
            free(line);
            return 2;
        }
        printf("%d %s\n", value, light_is_on(value, threshold) ? "ON" : "OFF");
    }
    free(line);
    if (!feof(stdin) || ferror(stdin) || fflush(stdout) == EOF || ferror(stdout)) {
        fprintf(stderr, "sample I/O failed\n");
        return 1;
    }
    return 0;
}

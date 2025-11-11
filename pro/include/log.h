#ifndef LOG_H
#define LOG_H

#include <stdbool.h>
#include <stdio.h>

typedef struct {
    bool enabled;
    FILE *stream;
    char path[256];
} Logger;

int logger_open(Logger *logger, const char *path);
void logger_close(Logger *logger);
void logger_write(Logger *logger, const char *event, int tick, int x, int y);

#endif

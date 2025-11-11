#include "log.h"

#include <string.h>

int logger_open(Logger *logger, const char *path) {
    logger->stream = fopen(path, "a");
    if (!logger->stream) {
        logger->enabled = false;
        return -1;
    }
    strncpy(logger->path, path, sizeof(logger->path) - 1);
    logger->path[sizeof(logger->path) - 1] = '\0';
    logger->enabled = true;
    return 0;
}

void logger_close(Logger *logger) {
    if (logger->stream) {
        fclose(logger->stream);
        logger->stream = NULL;
    }
    logger->enabled = false;
}

void logger_write(Logger *logger, const char *event, int tick, int x, int y) {
    if (!logger->enabled || !logger->stream) {
        return;
    }
    fprintf(logger->stream, "%s tick=%d x=%d y=%d\n", event, tick, x, y);
}

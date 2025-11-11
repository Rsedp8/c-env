#ifndef METRICS_H
#define METRICS_H

#include <stdio.h>
#include "entity.h"

typedef struct {
    FILE *stream;
    char path[256];
    int tick;
} Metrics;

int metrics_open(Metrics *metrics, const char *path);
void metrics_close(Metrics *metrics);
void metrics_write_header(Metrics *metrics);
void metrics_record(Metrics *metrics,
                    int tick,
                    int plant_count,
                    const EntityPool *herbivores,
                    const EntityPool *predators,
                    int herb_births,
                    int pred_births,
                    int herb_deaths,
                    int pred_deaths,
                    int herb_starve,
                    int pred_starve);

#endif

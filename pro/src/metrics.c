#include "metrics.h"

#include <string.h>

int metrics_open(Metrics *metrics, const char *path) {
    metrics->stream = fopen(path, "w");
    if (!metrics->stream) {
        return -1;
    }
    strncpy(metrics->path, path, sizeof(metrics->path) - 1);
    metrics->path[sizeof(metrics->path) - 1] = '\0';
    metrics->tick = 0;
    return 0;
}

void metrics_write_header(Metrics *metrics) {
    if (!metrics->stream) {
        return;
    }
    fprintf(metrics->stream,
            "tick,plants,herbivores,predators,herb_births,pred_births,herb_deaths,pred_deaths,herb_starve,pred_starve,herb_energy_mean,pred_energy_mean,herb_age_mean,pred_age_mean\n");
}

void metrics_close(Metrics *metrics) {
    if (metrics->stream) {
        fclose(metrics->stream);
        metrics->stream = NULL;
    }
}

static void pool_stats(const EntityPool *pool, double *energy_mean, double *age_mean) {
    if (pool->count == 0) {
        *energy_mean = 0.0;
        *age_mean = 0.0;
        return;
    }
    long long energy = 0;
    long long age = 0;
    for (size_t i = 0; i < pool->count; ++i) {
        energy += pool->items[i].energy;
        age += pool->items[i].age;
    }
    *energy_mean = (double)energy / pool->count;
    *age_mean = (double)age / pool->count;
}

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
                    int pred_starve) {
    if (!metrics->stream) {
        return;
    }
    double herb_energy_mean = 0.0;
    double herb_age_mean = 0.0;
    double pred_energy_mean = 0.0;
    double pred_age_mean = 0.0;
    pool_stats(herbivores, &herb_energy_mean, &herb_age_mean);
    pool_stats(predators, &pred_energy_mean, &pred_age_mean);

    fprintf(metrics->stream,
            "%d,%d,%zu,%zu,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f\n",
            tick,
            plant_count,
            herbivores->count,
            predators->count,
            herb_births,
            pred_births,
            herb_deaths,
            pred_deaths,
            herb_starve,
            pred_starve,
            herb_energy_mean,
            pred_energy_mean,
            herb_age_mean,
            pred_age_mean);
}

#ifndef SIM_H
#define SIM_H

#include "config.h"
#include "rules.h"
#include "rng.h"
#include "grid.h"
#include "entity.h"
#include "metrics.h"
#include "log.h"

typedef struct {
    Config config;
    RuleSet rules;
    RNG rng;
    Grid grid;
    EntityPool herbivores;
    EntityPool predators;
    Metrics metrics;
    Logger logger;
    int herb_births;
    int pred_births;
    int herb_deaths;
    int pred_deaths;
    int herb_starve;
    int pred_starve;
} Context;

int sim_init(Context *ctx, const Config *cfg);
void sim_run(Context *ctx);
void sim_destroy(Context *ctx);

#endif

#ifndef RULES_H
#define RULES_H

#include "config.h"

typedef struct {
    int plant_regrow_delay;
    int plant_growth_chance;
    int plant_spread_chance;

    int herb_move_cost;
    int herb_eat_gain;
    int herb_repro_cost;
    double herb_repro_prob;
    int herb_max_age;
    int herb_energy_loss;
    int herb_cooldown_ticks;

    int pred_move_cost;
    int pred_eat_gain;
    int pred_repro_cost;
    double pred_repro_prob;
    int pred_max_age;
    int pred_energy_loss;
    int pred_cooldown_ticks;
} RuleSet;

void rules_from_config(RuleSet *rules, const Config *cfg);

#endif

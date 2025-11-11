#include "rules.h"

void rules_from_config(RuleSet *rules, const Config *cfg) {
    rules->plant_regrow_delay = cfg->plant_regrow_delay;
    rules->plant_growth_chance = cfg->plant_growth_chance;
    rules->plant_spread_chance = cfg->plant_spread_chance;

    rules->herb_move_cost = cfg->herb_move_cost;
    rules->herb_eat_gain = cfg->herb_eat_gain;
    rules->herb_repro_cost = cfg->herb_repro_cost;
    rules->herb_repro_prob = cfg->herb_repro_prob;
    rules->herb_max_age = cfg->herb_max_age;
    rules->herb_energy_loss = cfg->herb_energy_loss;
    rules->herb_cooldown_ticks = cfg->herb_cooldown_ticks;

    rules->pred_move_cost = cfg->pred_move_cost;
    rules->pred_eat_gain = cfg->pred_eat_gain;
    rules->pred_repro_cost = cfg->pred_repro_cost;
    rules->pred_repro_prob = cfg->pred_repro_prob;
    rules->pred_max_age = cfg->pred_max_age;
    rules->pred_energy_loss = cfg->pred_energy_loss;
    rules->pred_cooldown_ticks = cfg->pred_cooldown_ticks;
}

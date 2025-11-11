#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>
#include <stdint.h>

#define CONFIG_PATH_MAX 256

typedef struct {
    int grid_w;
    int grid_h;
    int ticks;
    uint64_t seed;
    int init_plants;
    int init_herb;
    int init_pred;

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

    int ascii_interval;
    char metrics_path[CONFIG_PATH_MAX];
    char log_path[CONFIG_PATH_MAX];
    bool log_enabled;
} Config;

void config_set_defaults(Config *cfg);
int config_load_file(Config *cfg, const char *path);
int config_apply_key(Config *cfg, const char *key, const char *value);

#endif

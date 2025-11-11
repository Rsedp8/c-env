#include "config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void config_set_defaults(Config *cfg) {
    cfg->grid_w = 80;
    cfg->grid_h = 50;
    cfg->ticks = 200;
    cfg->seed = 1337u;
    cfg->init_plants = 1200;
    cfg->init_herb = 120;
    cfg->init_pred = 25;
    cfg->plant_regrow_delay = 4;
    cfg->plant_growth_chance = 6;
    cfg->plant_spread_chance = 10;
    cfg->herb_move_cost = 1;
    cfg->herb_eat_gain = 6;
    cfg->herb_repro_cost = 12;
    cfg->herb_repro_prob = 0.18;
    cfg->herb_max_age = 250;
    cfg->herb_energy_loss = 1;
    cfg->herb_cooldown_ticks = 4;
    cfg->pred_move_cost = 2;
    cfg->pred_eat_gain = 16;
    cfg->pred_repro_cost = 20;
    cfg->pred_repro_prob = 0.12;
    cfg->pred_max_age = 300;
    cfg->pred_energy_loss = 2;
    cfg->pred_cooldown_ticks = 6;
    cfg->ascii_interval = 0;
    cfg->log_enabled = false;
    snprintf(cfg->metrics_path, sizeof(cfg->metrics_path), "metrics.csv");
    snprintf(cfg->log_path, sizeof(cfg->log_path), "ecosim.log");
}

static char *trim(char *s) {
    while (*s && isspace((unsigned char)*s)) {
        ++s;
    }
    if (*s == 0) {
        return s;
    }
    char *end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) {
        *end-- = '\0';
    }
    return s;
}

int config_apply_key(Config *cfg, const char *key, const char *value) {
    if (strcmp(key, "grid_w") == 0) cfg->grid_w = atoi(value);
    else if (strcmp(key, "grid_h") == 0) cfg->grid_h = atoi(value);
    else if (strcmp(key, "ticks") == 0) cfg->ticks = atoi(value);
    else if (strcmp(key, "seed") == 0) cfg->seed = (uint64_t)strtoull(value, NULL, 10);
    else if (strcmp(key, "init_plants") == 0) cfg->init_plants = atoi(value);
    else if (strcmp(key, "init_herb") == 0) cfg->init_herb = atoi(value);
    else if (strcmp(key, "init_pred") == 0) cfg->init_pred = atoi(value);
    else if (strcmp(key, "plant_regrow_delay") == 0) cfg->plant_regrow_delay = atoi(value);
    else if (strcmp(key, "plant_growth_chance") == 0) cfg->plant_growth_chance = atoi(value);
    else if (strcmp(key, "plant_spread_chance") == 0) cfg->plant_spread_chance = atoi(value);
    else if (strcmp(key, "herb_move_cost") == 0) cfg->herb_move_cost = atoi(value);
    else if (strcmp(key, "herb_eat_gain") == 0) cfg->herb_eat_gain = atoi(value);
    else if (strcmp(key, "herb_repro_cost") == 0) cfg->herb_repro_cost = atoi(value);
    else if (strcmp(key, "herb_repro_prob") == 0) cfg->herb_repro_prob = atof(value);
    else if (strcmp(key, "herb_max_age") == 0) cfg->herb_max_age = atoi(value);
    else if (strcmp(key, "herb_energy_loss") == 0) cfg->herb_energy_loss = atoi(value);
    else if (strcmp(key, "herb_cooldown_ticks") == 0) cfg->herb_cooldown_ticks = atoi(value);
    else if (strcmp(key, "pred_move_cost") == 0) cfg->pred_move_cost = atoi(value);
    else if (strcmp(key, "pred_eat_gain") == 0) cfg->pred_eat_gain = atoi(value);
    else if (strcmp(key, "pred_repro_cost") == 0) cfg->pred_repro_cost = atoi(value);
    else if (strcmp(key, "pred_repro_prob") == 0) cfg->pred_repro_prob = atof(value);
    else if (strcmp(key, "pred_max_age") == 0) cfg->pred_max_age = atoi(value);
    else if (strcmp(key, "pred_energy_loss") == 0) cfg->pred_energy_loss = atoi(value);
    else if (strcmp(key, "pred_cooldown_ticks") == 0) cfg->pred_cooldown_ticks = atoi(value);
    else if (strcmp(key, "ascii_interval") == 0) cfg->ascii_interval = atoi(value);
    else if (strcmp(key, "metrics_path") == 0) {
        strncpy(cfg->metrics_path, value, sizeof(cfg->metrics_path) - 1);
        cfg->metrics_path[sizeof(cfg->metrics_path) - 1] = '\0';
    } else if (strcmp(key, "log_path") == 0) {
        strncpy(cfg->log_path, value, sizeof(cfg->log_path) - 1);
        cfg->log_path[sizeof(cfg->log_path) - 1] = '\0';
    } else if (strcmp(key, "log_enabled") == 0) {
        cfg->log_enabled = atoi(value) != 0;
    } else {
        return -1;
    }
    return 0;
}

int config_load_file(Config *cfg, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) {
        return -1;
    }
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char *comment = strchr(line, '#');
        if (comment) {
            *comment = '\0';
        }
        char *trimmed = trim(line);
        if (*trimmed == '\0') {
            continue;
        }
        char *eq = strchr(trimmed, '=');
        if (!eq) {
            continue;
        }
        *eq = '\0';
        char *key = trim(trimmed);
        char *value = trim(eq + 1);
        config_apply_key(cfg, key, value);
    }
    fclose(f);
    return 0;
}

#include "cli.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int cli_parse(int argc, char **argv, Config *cfg) {
    const char *config_path = "ecosim.cfg";
    config_set_defaults(cfg);

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
            config_path = argv[++i];
        }
    }

    config_load_file(cfg, config_path);

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--config") == 0) {
            ++i;
        } else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            cfg->seed = (uint64_t)strtoull(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--ticks") == 0 && i + 1 < argc) {
            cfg->ticks = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--grid-w") == 0 && i + 1 < argc) {
            cfg->grid_w = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--grid-h") == 0 && i + 1 < argc) {
            cfg->grid_h = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--init-plants") == 0 && i + 1 < argc) {
            cfg->init_plants = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--init-herb") == 0 && i + 1 < argc) {
            cfg->init_herb = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--init-pred") == 0 && i + 1 < argc) {
            cfg->init_pred = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--log") == 0) {
            cfg->log_enabled = true;
        } else if (strcmp(argv[i], "--log-path") == 0 && i + 1 < argc) {
            strncpy(cfg->log_path, argv[++i], sizeof(cfg->log_path) - 1);
            cfg->log_path[sizeof(cfg->log_path) - 1] = '\0';
        } else if (strcmp(argv[i], "--metrics") == 0 && i + 1 < argc) {
            strncpy(cfg->metrics_path, argv[++i], sizeof(cfg->metrics_path) - 1);
            cfg->metrics_path[sizeof(cfg->metrics_path) - 1] = '\0';
        } else if (strcmp(argv[i], "--ascii") == 0 && i + 1 < argc) {
            cfg->ascii_interval = atoi(argv[++i]);
        }
    }

    if (cfg->grid_w <= 0 || cfg->grid_h <= 0) {
        fprintf(stderr, "Grid size must be positive\n");
        return -1;
    }
    if (cfg->ticks <= 0) {
        fprintf(stderr, "Tick count must be positive\n");
        return -1;
    }
    return 0;
}

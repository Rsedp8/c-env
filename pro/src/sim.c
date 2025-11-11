#define _POSIX_C_SOURCE 200809L
#include "sim.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

static void sync_entity_maps(Context *ctx) {
    Cell *front = grid_front(&ctx->grid);
    Cell *back = grid_back(&ctx->grid);
    for (size_t i = 0; i < ctx->grid.cell_count; ++i) {
        front[i].herb = -1;
        front[i].pred = -1;
        back[i].herb = -1;
        back[i].pred = -1;
    }
    for (size_t i = 0; i < ctx->herbivores.count; ++i) {
        int cell = grid_index(&ctx->grid, ctx->herbivores.items[i].x, ctx->herbivores.items[i].y);
        front[cell].herb = (int)i;
        back[cell].herb = (int)i;
    }
    for (size_t i = 0; i < ctx->predators.count; ++i) {
        int cell = grid_index(&ctx->grid, ctx->predators.items[i].x, ctx->predators.items[i].y);
        front[cell].pred = (int)i;
        back[cell].pred = (int)i;
    }
}

static void mark_entity(Cell *buffer, const Grid *grid, const Entity *entity, size_t index, bool herb) {
    int cell = grid_index(grid, entity->x, entity->y);
    if (herb) {
        buffer[cell].herb = (int)index;
    } else {
        buffer[cell].pred = (int)index;
    }
}

static void place_initial(Context *ctx) {
    Cell *front = grid_front(&ctx->grid);
    for (int i = 0; i < ctx->config.init_plants; ++i) {
        int cell = rng_range(&ctx->rng, (int)ctx->grid.cell_count);
        front[cell].plant = true;
        front[cell].regrow = 0;
    }

    size_t capacity = ctx->grid.cell_count;
    for (int i = 0; i < ctx->config.init_herb; ++i) {
        Entity e = {
            .species = SPECIES_HERBIVORE,
            .x = rng_range(&ctx->rng, ctx->config.grid_w),
            .y = rng_range(&ctx->rng, ctx->config.grid_h),
            .energy = ctx->rules.herb_repro_cost,
            .age = 0,
            .cooldown = ctx->rules.herb_cooldown_ticks
        };
        if (ctx->herbivores.count < capacity) {
            entity_pool_spawn(&ctx->herbivores, &e);
        }
    }

    for (int i = 0; i < ctx->config.init_pred; ++i) {
        Entity e = {
            .species = SPECIES_PREDATOR,
            .x = rng_range(&ctx->rng, ctx->config.grid_w),
            .y = rng_range(&ctx->rng, ctx->config.grid_h),
            .energy = ctx->rules.pred_repro_cost,
            .age = 0,
            .cooldown = ctx->rules.pred_cooldown_ticks
        };
        if (ctx->predators.count < capacity) {
            entity_pool_spawn(&ctx->predators, &e);
        }
    }

    sync_entity_maps(ctx);
}

int sim_init(Context *ctx, const Config *cfg) {
    ctx->config = *cfg;
    rules_from_config(&ctx->rules, cfg);
    rng_seed(&ctx->rng, cfg->seed);
    if (grid_init(&ctx->grid, cfg->grid_w, cfg->grid_h) != 0) {
        return -1;
    }
    size_t capacity = (size_t)cfg->grid_w * (size_t)cfg->grid_h;
    if (entity_pool_init(&ctx->herbivores, capacity) != 0) {
        return -1;
    }
    if (entity_pool_init(&ctx->predators, capacity) != 0) {
        return -1;
    }

    ctx->herb_births = ctx->pred_births = 0;
    ctx->herb_deaths = ctx->pred_deaths = 0;
    ctx->herb_starve = ctx->pred_starve = 0;

    if (metrics_open(&ctx->metrics, cfg->metrics_path) == 0) {
        metrics_write_header(&ctx->metrics);
    } else {
        ctx->metrics.stream = NULL;
    }

    ctx->logger.enabled = false;
    ctx->logger.stream = NULL;
    if (cfg->log_enabled) {
        if (logger_open(&ctx->logger, cfg->log_path) != 0) {
            fprintf(stderr, "Failed to open log file %s\n", cfg->log_path);
        }
    }

    place_initial(ctx);
    return 0;
}

static void plant_phase(Context *ctx) {
    const Cell *src = grid_front_const(&ctx->grid);
    Cell *dst = grid_back(&ctx->grid);
    for (size_t i = 0; i < ctx->grid.cell_count; ++i) {
        dst[i].plant = src[i].plant;
        dst[i].regrow = src[i].regrow;
        if (!src[i].plant) {
            if (dst[i].regrow > 0) {
                dst[i].regrow -= 1;
            } else if (ctx->rules.plant_growth_chance > 0 &&
                       rng_range(&ctx->rng, 100) < ctx->rules.plant_growth_chance) {
                dst[i].plant = true;
            }
        }
        if (src[i].plant && ctx->rules.plant_spread_chance > 0 &&
            rng_range(&ctx->rng, 100) < ctx->rules.plant_spread_chance) {
            int dir = rng_range(&ctx->rng, 4);
            int x = (int)(i % ctx->grid.width) + DIRS[dir][0];
            int y = (int)(i / ctx->grid.width) + DIRS[dir][1];
            if (grid_in_bounds(&ctx->grid, x, y)) {
                int neighbor = grid_index(&ctx->grid, x, y);
                dst[neighbor].plant = true;
            }
        }
    }
}

static int pick_move(Context *ctx, const Entity *entity) {
    for (int attempt = 0; attempt < 4; ++attempt) {
        int dir = rng_range(&ctx->rng, 4);
        int nx = entity->x + DIRS[dir][0];
        int ny = entity->y + DIRS[dir][1];
        if (grid_in_bounds(&ctx->grid, nx, ny)) {
            return grid_index(&ctx->grid, nx, ny);
        }
    }
    return grid_index(&ctx->grid, entity->x, entity->y);
}

static void herb_reproduce(Context *ctx, Cell *dst, Entity *parent, int tick) {
    if (parent->energy < ctx->rules.herb_repro_cost || parent->cooldown > 0) {
        return;
    }
    if (rng_unit(&ctx->rng) > ctx->rules.herb_repro_prob) {
        return;
    }
    for (int attempt = 0; attempt < 4; ++attempt) {
        int dir = rng_range(&ctx->rng, 4);
        int nx = parent->x + DIRS[dir][0];
        int ny = parent->y + DIRS[dir][1];
        if (!grid_in_bounds(&ctx->grid, nx, ny)) {
            continue;
        }
        int target = grid_index(&ctx->grid, nx, ny);
        if (dst[target].herb == -1) {
            Entity child = {
                .species = SPECIES_HERBIVORE,
                .x = nx,
                .y = ny,
                .energy = ctx->rules.herb_repro_cost / 2,
                .age = 0,
                .cooldown = ctx->rules.herb_cooldown_ticks
            };
            size_t idx = entity_pool_spawn(&ctx->herbivores, &child);
            if (idx < ctx->herbivores.count) {
                dst[target].herb = (int)idx;
                parent->energy -= ctx->rules.herb_repro_cost;
                parent->cooldown = ctx->rules.herb_cooldown_ticks;
                ctx->herb_births++;
                if (ctx->logger.enabled) {
                    logger_write(&ctx->logger, "birth herb", tick, child.x, child.y);
                }
            }
            break;
        }
    }
}

static void predator_reproduce(Context *ctx, Cell *dst, Entity *parent, int tick) {
    if (parent->energy < ctx->rules.pred_repro_cost || parent->cooldown > 0) {
        return;
    }
    if (rng_unit(&ctx->rng) > ctx->rules.pred_repro_prob) {
        return;
    }
    for (int attempt = 0; attempt < 4; ++attempt) {
        int dir = rng_range(&ctx->rng, 4);
        int nx = parent->x + DIRS[dir][0];
        int ny = parent->y + DIRS[dir][1];
        if (!grid_in_bounds(&ctx->grid, nx, ny)) {
            continue;
        }
        int target = grid_index(&ctx->grid, nx, ny);
        if (dst[target].pred == -1 && dst[target].herb == -1) {
            Entity child = {
                .species = SPECIES_PREDATOR,
                .x = nx,
                .y = ny,
                .energy = ctx->rules.pred_repro_cost / 2,
                .age = 0,
                .cooldown = ctx->rules.pred_cooldown_ticks
            };
            size_t idx = entity_pool_spawn(&ctx->predators, &child);
            if (idx < ctx->predators.count) {
                dst[target].pred = (int)idx;
                parent->energy -= ctx->rules.pred_repro_cost;
                parent->cooldown = ctx->rules.pred_cooldown_ticks;
                ctx->pred_births++;
                if (ctx->logger.enabled) {
                    logger_write(&ctx->logger, "birth pred", tick, child.x, child.y);
                }
            }
            break;
        }
    }
}

static void herb_phase(Context *ctx, int tick) {
    Cell *dst = grid_back(&ctx->grid);
    size_t index = 0;
    while (index < ctx->herbivores.count) {
        Entity *entity = &ctx->herbivores.items[index];
        int origin = grid_index(&ctx->grid, entity->x, entity->y);
        int target = pick_move(ctx, entity);
        bool staying = target == origin;
        if (staying || dst[target].herb == -1) {
            if (!staying) {
                dst[origin].herb = -1;
                entity->x = target % ctx->grid.width;
                entity->y = target / ctx->grid.width;
            }
            dst[target].herb = (int)index;
        } else {
            target = origin;
        }
        if (dst[target].plant) {
            entity->energy += ctx->rules.herb_eat_gain;
            dst[target].plant = false;
            dst[target].regrow = ctx->rules.plant_regrow_delay;
            if (ctx->logger.enabled) {
                logger_write(&ctx->logger, "eat plant", tick, entity->x, entity->y);
            }
        }
        entity->energy -= ctx->rules.herb_move_cost;
        entity->energy -= ctx->rules.herb_energy_loss;
        entity->age += 1;
        if (entity->cooldown > 0) {
            entity->cooldown -= 1;
        }
        bool died = false;
        bool starved = false;
        if (entity->energy <= 0) {
            died = true;
            starved = true;
        } else if (entity->age >= ctx->rules.herb_max_age) {
            died = true;
        }
        if (died) {
            dst[target].herb = -1;
            ctx->herb_deaths++;
            if (starved) {
                ctx->herb_starve++;
            }
            if (ctx->logger.enabled) {
                logger_write(&ctx->logger, "death herb", tick, entity->x, entity->y);
            }
            size_t next_index = entity_pool_remove(&ctx->herbivores, index);
            if (next_index < ctx->herbivores.count) {
                mark_entity(dst, &ctx->grid, &ctx->herbivores.items[next_index], next_index, true);
            }
            continue;
        }
        herb_reproduce(ctx, dst, entity, tick);
        ++index;
    }
}

static size_t remove_herb_by_index(Context *ctx, Cell *dst, size_t herb_index) {
    if (herb_index >= ctx->herbivores.count) {
        return ctx->herbivores.count;
    }
    int cell = grid_index(&ctx->grid, ctx->herbivores.items[herb_index].x, ctx->herbivores.items[herb_index].y);
    dst[cell].herb = -1;
    size_t replacement = entity_pool_remove(&ctx->herbivores, herb_index);
    if (replacement < ctx->herbivores.count) {
        mark_entity(dst, &ctx->grid, &ctx->herbivores.items[replacement], replacement, true);
    }
    return replacement;
}

static void predator_phase(Context *ctx, int tick) {
    const Cell *src = grid_front_const(&ctx->grid);
    Cell *dst = grid_back(&ctx->grid);
    size_t index = 0;
    while (index < ctx->predators.count) {
        Entity *pred = &ctx->predators.items[index];
        int origin = grid_index(&ctx->grid, pred->x, pred->y);
        int target = origin;
        for (int d = 0; d < 4; ++d) {
            int nx = pred->x + DIRS[d][0];
            int ny = pred->y + DIRS[d][1];
            if (!grid_in_bounds(&ctx->grid, nx, ny)) {
                continue;
            }
            int cell = grid_index(&ctx->grid, nx, ny);
            if (src[cell].herb != -1) {
                target = cell;
                break;
            }
        }
        if (target == origin) {
            target = pick_move(ctx, pred);
        }
        bool staying = target == origin;
        if (staying || dst[target].pred == -1) {
            if (!staying) {
                dst[origin].pred = -1;
                pred->x = target % ctx->grid.width;
                pred->y = target / ctx->grid.width;
            }
            dst[target].pred = (int)index;
        } else {
            target = origin;
        }
        if (dst[target].herb != -1) {
            size_t eaten_index = (size_t)dst[target].herb;
            remove_herb_by_index(ctx, dst, eaten_index);
            pred->energy += ctx->rules.pred_eat_gain;
            if (ctx->logger.enabled) {
                logger_write(&ctx->logger, "eat herb", tick, pred->x, pred->y);
            }
        }
        pred->energy -= ctx->rules.pred_move_cost;
        pred->energy -= ctx->rules.pred_energy_loss;
        pred->age += 1;
        if (pred->cooldown > 0) {
            pred->cooldown -= 1;
        }
        bool died = false;
        bool starved = false;
        if (pred->energy <= 0) {
            died = true;
            starved = true;
        } else if (pred->age >= ctx->rules.pred_max_age) {
            died = true;
        }
        if (died) {
            dst[target].pred = -1;
            ctx->pred_deaths++;
            if (starved) {
                ctx->pred_starve++;
            }
            if (ctx->logger.enabled) {
                logger_write(&ctx->logger, "death pred", tick, pred->x, pred->y);
            }
            size_t replacement = entity_pool_remove(&ctx->predators, index);
            if (replacement < ctx->predators.count) {
                mark_entity(dst, &ctx->grid, &ctx->predators.items[replacement], replacement, false);
            }
            continue;
        }
        predator_reproduce(ctx, dst, pred, tick);
        ++index;
    }
}

static int count_plants(const Context *ctx) {
    const Cell *cells = grid_front_const(&ctx->grid);
    int count = 0;
    for (size_t i = 0; i < ctx->grid.cell_count; ++i) {
        if (cells[i].plant) {
            ++count;
        }
    }
    return count;
}

static void ascii_dump(const Context *ctx, int tick) {
    if (ctx->config.ascii_interval <= 0) {
        return;
    }
    if (tick % ctx->config.ascii_interval != 0) {
        return;
    }
    printf("--- tick %d ---\n", tick);
    const Cell *cells = grid_front_const(&ctx->grid);
    for (int y = 0; y < ctx->config.grid_h; ++y) {
        for (int x = 0; x < ctx->config.grid_w; ++x) {
            int cell = grid_index(&ctx->grid, x, y);
            char c = '.';
            if (cells[cell].plant) {
                c = '*';
            }
            if (cells[cell].herb != -1) {
                c = 'h';
            }
            if (cells[cell].pred != -1) {
                c = 'P';
            }
            putchar(c);
        }
        putchar('\n');
    }
}

void sim_run(Context *ctx) {
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    sync_entity_maps(ctx);

    int plant_min = INT_MAX, herb_min = INT_MAX, pred_min = INT_MAX;
    int plant_max = 0, herb_max = 0, pred_max = 0;
    long long plant_sum = 0, herb_sum = 0, pred_sum = 0;

    for (int tick = 1; tick <= ctx->config.ticks; ++tick) {
        ctx->herb_births = ctx->pred_births = 0;
        ctx->herb_deaths = ctx->pred_deaths = 0;
        ctx->herb_starve = ctx->pred_starve = 0;

        grid_prepare_next(&ctx->grid);
        plant_phase(ctx);
        grid_swap(&ctx->grid);

        grid_prepare_next(&ctx->grid);
        herb_phase(ctx, tick);
        grid_swap(&ctx->grid);

        grid_prepare_next(&ctx->grid);
        predator_phase(ctx, tick);
        grid_swap(&ctx->grid);

        sync_entity_maps(ctx);

        int plant_count = count_plants(ctx);
        int herb_count = (int)ctx->herbivores.count;
        int pred_count = (int)ctx->predators.count;

        plant_min = plant_min < plant_count ? plant_min : plant_count;
        herb_min = herb_min < herb_count ? herb_min : herb_count;
        pred_min = pred_min < pred_count ? pred_min : pred_count;

        plant_max = plant_max > plant_count ? plant_max : plant_count;
        herb_max = herb_max > herb_count ? herb_max : herb_count;
        pred_max = pred_max > pred_count ? pred_max : pred_count;

        plant_sum += plant_count;
        herb_sum += herb_count;
        pred_sum += pred_count;

        printf("tick %5d : plants=%6d herb=%5d pred=%4d\n", tick, plant_count, herb_count, pred_count);
        ascii_dump(ctx, tick);

        metrics_record(&ctx->metrics,
                       tick,
                       plant_count,
                       &ctx->herbivores,
                       &ctx->predators,
                       ctx->herb_births,
                       ctx->pred_births,
                       ctx->herb_deaths,
                       ctx->pred_deaths,
                       ctx->herb_starve,
                       ctx->pred_starve);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed_ms = (double)(end.tv_sec - start.tv_sec) * 1000.0 +
                        (double)(end.tv_nsec - start.tv_nsec) / 1e6;

    printf("Min counts   plants=%d herb=%d pred=%d\n", plant_min, herb_min, pred_min);
    printf("Avg counts   plants=%.2f herb=%.2f pred=%.2f\n",
           (double)plant_sum / ctx->config.ticks,
           (double)herb_sum / ctx->config.ticks,
           (double)pred_sum / ctx->config.ticks);
    printf("Max counts   plants=%d herb=%d pred=%d\n", plant_max, herb_max, pred_max);
    printf("Elapsed time %.2f ms\n", elapsed_ms);
}

void sim_destroy(Context *ctx) {
    metrics_close(&ctx->metrics);
    logger_close(&ctx->logger);
    entity_pool_destroy(&ctx->herbivores);
    entity_pool_destroy(&ctx->predators);
    grid_destroy(&ctx->grid);
}

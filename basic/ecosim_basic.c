#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <limits.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef enum {
    CELL_EMPTY = 0,
    CELL_PLANT = 1
} CellState;

typedef struct {
    int x;
    int y;
    int energy;
} Entity;

typedef struct {
    uint32_t state;
} RNG;

static void rng_seed(RNG *rng, uint32_t seed) {
    if (seed == 0) {
        seed = 0xA341316C;
    }
    rng->state = seed;
}

static uint32_t rng_next(RNG *rng) {
    uint32_t x = rng->state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->state = x;
    return x;
}

static int rng_range(RNG *rng, int max_value) {
    return (int)(rng_next(rng) % (uint32_t)max_value);
}

typedef struct {
    int width;
    int height;
    int cell_count;
    uint8_t *plants;
    int *herb_cell;
    int *pred_cell;
    Entity *herbivores;
    Entity *predators;
    size_t herb_count;
    size_t pred_count;
} World;

static inline int cell_index(const World *world, int x, int y) {
    return y * world->width + x;
}

static World world_create(int width, int height) {
    World w;
    w.width = width;
    w.height = height;
    w.cell_count = width * height;
    w.plants = calloc((size_t)w.cell_count, sizeof(uint8_t));
    w.herb_cell = malloc((size_t)w.cell_count * sizeof(int));
    w.pred_cell = malloc((size_t)w.cell_count * sizeof(int));
    w.herbivores = malloc((size_t)w.cell_count * sizeof(Entity));
    w.predators = malloc((size_t)w.cell_count * sizeof(Entity));
    w.herb_count = 0;
    w.pred_count = 0;

    if (!w.plants || !w.herb_cell || !w.pred_cell || !w.herbivores || !w.predators) {
        fprintf(stderr, "Allocation failed\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < w.cell_count; ++i) {
        w.herb_cell[i] = -1;
        w.pred_cell[i] = -1;
    }

    return w;
}

static void world_destroy(World *world) {
    free(world->plants);
    free(world->herb_cell);
    free(world->pred_cell);
    free(world->herbivores);
    free(world->predators);
}

static void place_random_plants(World *world, RNG *rng, int count) {
    for (int i = 0; i < count; ++i) {
        int cell = rng_range(rng, world->cell_count);
        world->plants[cell] = CELL_PLANT;
    }
}

static void place_random_entities(World *world, RNG *rng, int count, bool herbivore, int initial_energy) {
    for (int i = 0; i < count; ++i) {
        for (int attempts = 0; attempts < world->cell_count * 4; ++attempts) {
            int cell = rng_range(rng, world->cell_count);
            if (herbivore) {
                if (world->herb_cell[cell] == -1) {
                    Entity e = {cell % world->width, cell / world->width, initial_energy};
                    world->herbivores[world->herb_count] = e;
                    world->herb_cell[cell] = (int)world->herb_count;
                    world->herb_count++;
                    break;
                }
            } else {
                if (world->pred_cell[cell] == -1 && world->herb_cell[cell] == -1) {
                    Entity e = {cell % world->width, cell / world->width, initial_energy};
                    world->predators[world->pred_count] = e;
                    world->pred_cell[cell] = (int)world->pred_count;
                    world->pred_count++;
                    break;
                }
            }
        }
    }
}

static void swap_and_pop(Entity *array, int *cell_map, size_t *count, size_t index, const World *world) {
    size_t last = *count - 1;
    if (index != last) {
        array[index] = array[last];
        int new_cell = cell_index(world, array[index].x, array[index].y);
        cell_map[new_cell] = (int)index;
    }
    (*count)--;
}

static void remove_herb(World *world, size_t idx) {
    int cell = cell_index(world, world->herbivores[idx].x, world->herbivores[idx].y);
    world->herb_cell[cell] = -1;
    swap_and_pop(world->herbivores, world->herb_cell, &world->herb_count, idx, world);
}

static void remove_pred(World *world, size_t idx) {
    int cell = cell_index(world, world->predators[idx].x, world->predators[idx].y);
    world->pred_cell[cell] = -1;
    swap_and_pop(world->predators, world->pred_cell, &world->pred_count, idx, world);
}

typedef struct {
    int plant_min;
    int plant_max;
    long long plant_sum;
    int herb_min;
    int herb_max;
    long long herb_sum;
    int pred_min;
    int pred_max;
    long long pred_sum;
} Summary;

static void summary_init(Summary *summary, int plants, int herb, int pred) {
    summary->plant_min = summary->plant_max = plants;
    summary->herb_min = summary->herb_max = herb;
    summary->pred_min = summary->pred_max = pred;
    summary->plant_sum = plants;
    summary->herb_sum = herb;
    summary->pred_sum = pred;
}

static void summary_update(Summary *summary, int plants, int herb, int pred) {
    summary->plant_min = MIN(summary->plant_min, plants);
    summary->plant_max = MAX(summary->plant_max, plants);
    summary->plant_sum += plants;

    summary->herb_min = MIN(summary->herb_min, herb);
    summary->herb_max = MAX(summary->herb_max, herb);
    summary->herb_sum += herb;

    summary->pred_min = MIN(summary->pred_min, pred);
    summary->pred_max = MAX(summary->pred_max, pred);
    summary->pred_sum += pred;
}

static void maybe_spawn_plant(World *world, RNG *rng) {
    const int spread_attempts = world->cell_count / 4 + 1;
    for (int i = 0; i < spread_attempts; ++i) {
        int cell = rng_range(rng, world->cell_count);
        if (!world->plants[cell]) {
            world->plants[cell] = CELL_PLANT;
        }
    }
}

static void plant_step(World *world, RNG *rng) {
    (void)rng;
    for (int i = 0; i < world->cell_count; ++i) {
        if (world->plants[i]) {
            continue;
        }
        if (rng_range(rng, 100) < 5) {
            world->plants[i] = CELL_PLANT;
        }
    }
    maybe_spawn_plant(world, rng);
}

static void spawn_herb(World *world, RNG *rng, Entity *parent) {
    static const int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    for (int attempt = 0; attempt < 4; ++attempt) {
        const int *d = dirs[rng_range(rng, 4)];
        int nx = parent->x + d[0];
        int ny = parent->y + d[1];
        if (nx < 0 || nx >= world->width || ny < 0 || ny >= world->height) {
            continue;
        }
        int cell = cell_index(world, nx, ny);
        if (world->herb_cell[cell] == -1) {
            Entity child = {nx, ny, parent->energy / 2};
            parent->energy /= 2;
            world->herbivores[world->herb_count] = child;
            world->herb_cell[cell] = (int)world->herb_count;
            world->herb_count++;
            break;
        }
    }
}

static void spawn_pred(World *world, RNG *rng, Entity *parent) {
    static const int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    for (int attempt = 0; attempt < 4; ++attempt) {
        const int *d = dirs[rng_range(rng, 4)];
        int nx = parent->x + d[0];
        int ny = parent->y + d[1];
        if (nx < 0 || nx >= world->width || ny < 0 || ny >= world->height) {
            continue;
        }
        int cell = cell_index(world, nx, ny);
        if (world->pred_cell[cell] == -1 && world->herb_cell[cell] == -1) {
            Entity child = {nx, ny, parent->energy / 2};
            parent->energy /= 2;
            world->predators[world->pred_count] = child;
            world->pred_cell[cell] = (int)world->pred_count;
            world->pred_count++;
            break;
        }
    }
}

static void herbivore_step(World *world, RNG *rng) {
    size_t i = 0;
    const int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    while (i < world->herb_count) {
        Entity *herb = &world->herbivores[i];
        int old_cell = cell_index(world, herb->x, herb->y);
        const int *dir = dirs[rng_range(rng, 4)];
        int nx = herb->x + dir[0];
        int ny = herb->y + dir[1];
        if (nx < 0 || nx >= world->width || ny < 0 || ny >= world->height) {
            nx = herb->x;
            ny = herb->y;
        }
        int new_cell = cell_index(world, nx, ny);
        if (world->herb_cell[new_cell] == -1 || new_cell == old_cell) {
            world->herb_cell[old_cell] = -1;
            world->herb_cell[new_cell] = (int)i;
            herb->x = nx;
            herb->y = ny;
        }

        if (world->plants[new_cell]) {
            herb->energy += 6;
            world->plants[new_cell] = CELL_EMPTY;
        }

        herb->energy -= 2;

        if (herb->energy <= 0) {
            remove_herb(world, i);
            continue;
        }

        if (herb->energy >= 20) {
            spawn_herb(world, rng, herb);
        }

        ++i;
    }
}

static void predator_step(World *world, RNG *rng) {
    size_t i = 0;
    const int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    while (i < world->pred_count) {
        Entity *pred = &world->predators[i];
        int best_dir = -1;
        for (int d = 0; d < 4; ++d) {
            int nx = pred->x + dirs[d][0];
            int ny = pred->y + dirs[d][1];
            if (nx < 0 || nx >= world->width || ny < 0 || ny >= world->height) {
                continue;
            }
            int cell = cell_index(world, nx, ny);
            if (world->herb_cell[cell] != -1) {
                best_dir = d;
                break;
            }
        }
        if (best_dir < 0) {
            best_dir = rng_range(rng, 4);
        }
        int nx = pred->x + dirs[best_dir][0];
        int ny = pred->y + dirs[best_dir][1];
        if (nx < 0 || nx >= world->width || ny < 0 || ny >= world->height) {
            nx = pred->x;
            ny = pred->y;
        }
        int old_cell = cell_index(world, pred->x, pred->y);
        int new_cell = cell_index(world, nx, ny);
        if ((world->pred_cell[new_cell] == -1 || new_cell == old_cell) && world->pred_cell[old_cell] == (int)i) {
            world->pred_cell[old_cell] = -1;
            world->pred_cell[new_cell] = (int)i;
            pred->x = nx;
            pred->y = ny;
        }

        if (world->herb_cell[new_cell] != -1) {
            size_t hidx = (size_t)world->herb_cell[new_cell];
            pred->energy += 15;
            remove_herb(world, hidx);
            world->herb_cell[new_cell] = -1;
        }

        pred->energy -= 3;

        if (pred->energy <= 0) {
            remove_pred(world, i);
            continue;
        }

        if (pred->energy >= 25) {
            spawn_pred(world, rng, pred);
        }

        ++i;
    }
}

static void print_summary(const Summary *summary, int ticks) {
    printf("Min counts   - plants:%d herb:%d pred:%d\n", summary->plant_min, summary->herb_min, summary->pred_min);
    printf("Avg counts   - plants:%.2f herb:%.2f pred:%.2f\n",
           (double)summary->plant_sum / ticks,
           (double)summary->herb_sum / ticks,
           (double)summary->pred_sum / ticks);
    printf("Max counts   - plants:%d herb:%d pred:%d\n", summary->plant_max, summary->herb_max, summary->pred_max);
}

int main(int argc, char **argv) {
    int width = 30;
    int height = 20;
    int ticks = 50;
    int init_plants = 200;
    int init_herb = 20;
    int init_pred = 8;
    uint32_t seed = 1234;

    if (argc > 1) width = atoi(argv[1]);
    if (argc > 2) height = atoi(argv[2]);
    if (argc > 3) ticks = atoi(argv[3]);
    if (argc > 4) init_plants = atoi(argv[4]);
    if (argc > 5) init_herb = atoi(argv[5]);
    if (argc > 6) init_pred = atoi(argv[6]);
    if (argc > 7) seed = (uint32_t)strtoul(argv[7], NULL, 10);

    if (width <= 0 || height <= 0 || ticks <= 0) {
        fprintf(stderr, "Invalid arguments.\n");
        return EXIT_FAILURE;
    }

    RNG rng;
    rng_seed(&rng, seed);

    World world = world_create(width, height);
    place_random_plants(&world, &rng, init_plants);
    place_random_entities(&world, &rng, init_herb, true, 12);
    place_random_entities(&world, &rng, init_pred, false, 18);

    Summary summary;
    summary_init(&summary, init_plants, (int)world.herb_count, (int)world.pred_count);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int t = 1; t <= ticks; ++t) {
        plant_step(&world, &rng);
        herbivore_step(&world, &rng);
        predator_step(&world, &rng);

        int plant_count = 0;
        for (int i = 0; i < world.cell_count; ++i) {
            if (world.plants[i]) {
                plant_count++;
            }
        }
        int herb_count = (int)world.herb_count;
        int pred_count = (int)world.pred_count;

        summary_update(&summary, plant_count, herb_count, pred_count);
        printf("Tick %3d: plants=%4d herb=%3d pred=%3d\n", t, plant_count, herb_count, pred_count);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed_ms = (double)(end.tv_sec - start.tv_sec) * 1000.0 + (double)(end.tv_nsec - start.tv_nsec) / 1e6;

    print_summary(&summary, ticks);
    printf("Elapsed time: %.2f ms\n", elapsed_ms);

    world_destroy(&world);
    return 0;
}

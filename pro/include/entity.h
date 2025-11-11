#ifndef ENTITY_H
#define ENTITY_H

#include <stddef.h>
#include <stdbool.h>

typedef enum {
    SPECIES_PLANT = 0,
    SPECIES_HERBIVORE = 1,
    SPECIES_PREDATOR = 2
} Species;

typedef struct {
    Species species;
    int x;
    int y;
    int energy;
    int age;
    int cooldown;
} Entity;

typedef struct {
    Entity *items;
    size_t count;
    size_t capacity;
} EntityPool;

int entity_pool_init(EntityPool *pool, size_t capacity);
void entity_pool_destroy(EntityPool *pool);
void entity_pool_reset(EntityPool *pool);
size_t entity_pool_spawn(EntityPool *pool, const Entity *entity);
size_t entity_pool_remove(EntityPool *pool, size_t index);

#endif

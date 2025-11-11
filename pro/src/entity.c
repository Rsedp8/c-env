#include "entity.h"

#include <stdlib.h>
#include <string.h>

int entity_pool_init(EntityPool *pool, size_t capacity) {
    pool->items = calloc(capacity, sizeof(Entity));
    if (!pool->items) {
        return -1;
    }
    pool->capacity = capacity;
    pool->count = 0;
    return 0;
}

void entity_pool_destroy(EntityPool *pool) {
    free(pool->items);
    pool->items = NULL;
    pool->capacity = 0;
    pool->count = 0;
}

void entity_pool_reset(EntityPool *pool) {
    pool->count = 0;
}

size_t entity_pool_spawn(EntityPool *pool, const Entity *entity) {
    if (pool->count >= pool->capacity) {
        return pool->count;
    }
    pool->items[pool->count] = *entity;
    return pool->count++;
}

size_t entity_pool_remove(EntityPool *pool, size_t index) {
    if (index >= pool->count) {
        return pool->count;
    }
    size_t last = pool->count - 1;
    if (index != last) {
        pool->items[index] = pool->items[last];
    }
    pool->count--;
    return index;
}

#include "grid.h"

#include <stdlib.h>
#include <string.h>

int grid_init(Grid *grid, int width, int height) {
    grid->width = width;
    grid->height = height;
    grid->cell_count = (size_t)width * (size_t)height;
    grid->front = calloc(grid->cell_count, sizeof(Cell));
    grid->back = calloc(grid->cell_count, sizeof(Cell));
    if (!grid->front || !grid->back) {
        return -1;
    }
    grid_clear_entities(grid, true);
    return 0;
}

void grid_destroy(Grid *grid) {
    free(grid->front);
    free(grid->back);
    grid->front = grid->back = NULL;
    grid->cell_count = 0;
}

void grid_clear_entities(Grid *grid, bool plants_too) {
    for (size_t i = 0; i < grid->cell_count; ++i) {
        if (plants_too) {
            grid->front[i].plant = false;
            grid->front[i].regrow = 0;
            grid->back[i].plant = false;
            grid->back[i].regrow = 0;
        }
        grid->front[i].herb = -1;
        grid->front[i].pred = -1;
        grid->back[i].herb = -1;
        grid->back[i].pred = -1;
    }
}

void grid_prepare_next(Grid *grid) {
    memcpy(grid->back, grid->front, grid->cell_count * sizeof(Cell));
}

void grid_swap(Grid *grid) {
    Cell *tmp = grid->front;
    grid->front = grid->back;
    grid->back = tmp;
}

int grid_index(const Grid *grid, int x, int y) {
    return y * grid->width + x;
}

bool grid_in_bounds(const Grid *grid, int x, int y) {
    return x >= 0 && y >= 0 && x < grid->width && y < grid->height;
}

Cell *grid_front(Grid *grid) {
    return grid->front;
}

Cell *grid_back(Grid *grid) {
    return grid->back;
}

const Cell *grid_front_const(const Grid *grid) {
    return grid->front;
}


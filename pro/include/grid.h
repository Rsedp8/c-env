#ifndef GRID_H
#define GRID_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    bool plant;
    int regrow;
    int herb;
    int pred;
} Cell;

typedef struct {
    int width;
    int height;
    size_t cell_count;
    Cell *front;
    Cell *back;
} Grid;

int grid_init(Grid *grid, int width, int height);
void grid_destroy(Grid *grid);
void grid_prepare_next(Grid *grid);
void grid_swap(Grid *grid);
int grid_index(const Grid *grid, int x, int y);
bool grid_in_bounds(const Grid *grid, int x, int y);
Cell *grid_front(Grid *grid);
Cell *grid_back(Grid *grid);
const Cell *grid_front_const(const Grid *grid);
void grid_clear_entities(Grid *grid, bool plants_too);

#endif

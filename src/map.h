#ifndef MAP_H
#define MAP_H

#include "player.h"
#include "entity.h"

#define MAP_WIDTH  20
#define MAP_HEIGHT 18

#define CELL_WALL       '#'
#define CELL_EMPTY      '.'
#define CELL_STAIR_DOWN 'D'
#define CELL_STAIR_UP   'U'

struct Map {
    int width;
    int height;
    char **cells;
    struct Entity *entities;
    int entity_count;
    int up_x;
    int up_y;
    int floors_passed;
};

int  map_generate_floor(struct Map **map, struct Player *player, int depth);
int  spawn_new_floor(struct Map **map, struct Player *player, int depth);
void map_render(const struct Map *map, const struct Player *player);
void map_free(struct Map **map);
void run_adventure(struct Player *player);

#endif

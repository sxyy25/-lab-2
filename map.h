#ifndef MAP_H
#define MAP_H

#include "player.h"

/* --- размеры и клетки --- */
#define MIN_MAP_SIZE      5
#define MAX_MAP_SIZE      30
#define CELL_EMPTY        '.'
#define CELL_WALL         '#'
#define CELL_HERO         '@'
#define CELL_STAIR_DOWN   'D'
#define CELL_STAIR_UP     'U'
#define CELL_UNKNOWN      '?'   /* туман войны */
#define CELL_RUBBLE       'R'   /* обломки */
#define CELL_BLOCKAGE     'B'   /* завал */

/* --- плотность препятствий --- */
#define OBST_MIN_PCT      15
#define OBST_MAX_PCT      30

/* --- туман войны --- */
#define VIS_MIN_RADIUS    3
#define VIS_MAX_RADIUS    5

/* --- экономика похода --- */
#define BASE_GOLD_REWARD     10  /* базовый множитель награды за этаж */
#define STEP_STAMINA_COST    1
#define FLOOR_TIME_COST      1   /* часов за переход на этаж */
#define FAINT_GOLD_DIVISOR   2   /* обморок: теряем половину золота */

/* --- команды движения --- */
#define CMD_UP    'w'
#define CMD_DOWN  's'
#define CMD_LEFT  'a'
#define CMD_RIGHT 'd'
#define CMD_HOME  'q'

/* --- направления (enum из задания) --- */
enum Direction {
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_QUIT
};

/* --- структура карты (лаб. 5) --- */
struct Map {
    char **cells;       /* указатель на двумерный динамический массив */
    int width;
    int height;
    int floors_passed;  /* счётчик пройденных этажей */
    int up_x, up_y;     /* лестница наверх */
    int down_x, down_y; /* лестница вниз */
    int vis_radius;     /* радиус тумана войны */
};

struct Map *map_create(int height, int width);
void map_free(struct Map **map);

int  map_generate_floor(struct Map *map, struct Player *player);
void map_render(const struct Map *map, int hero_x, int hero_y);

void run_adventure(struct GameState *state);

#endif /* MAP_H */

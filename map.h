#ifndef MAP_H
#define MAP_H

#include "player.h"   /* тот, в свою очередь, тянет entity.h */

/* --- размеры и клетки --- */
#define MIN_MAP_SIZE      5
#define MAX_MAP_SIZE      30
#define CELL_EMPTY        '.'
#define CELL_WALL         '#'
#define CELL_HERO         '@'
#define CELL_STAIR_DOWN   'D'
#define CELL_STAIR_UP     'U'
#define CELL_UNKNOWN      '?'   /* туман войны */
#define CELL_RUBBLE       'R'   /* обломки — сущность-ресурс (Дерево) */
#define CELL_BLOCKAGE     'B'   /* завал — сущность-ресурс (Камень)   */
#define CELL_HEAL         '+'   /* целебный куст */
#define CELL_MONSTER      'M'   /* монстр */
#define CELL_FOUNTAIN     'F'   /* фонтан эффектов (вариант 2) */
#define CELL_CRYSTAL      '*'   /* кристалл крови (вариант 2) */

/* --- туман войны --- */
#define VIS_MIN_RADIUS    3
#define VIS_MAX_RADIUS    5

/* --- экономика похода --- */
#define BASE_GOLD_REWARD     10
#define FLOOR_TIME_COST      1   /* часов за переход на этаж */
#define FAINT_GOLD_DIVISOR   2

/* --- команды движения --- */
#define CMD_UP    'w'
#define CMD_DOWN  's'
#define CMD_LEFT  'a'
#define CMD_RIGHT 'd'
#define CMD_HOME  'q'

enum Direction {
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_QUIT
};

/* --- структура карты --- */
struct Map {
    char **cells;
    int width;
    int height;
    int floors_passed;
    int up_x, up_y;
    int down_x, down_y;
    int vis_radius;
    /* --- лаб. 6: массив сущностей этажа --- */
    struct Entity *entities;
    int entity_count;
};

struct Map *map_create(int height, int width);
void map_free(struct Map **map);

int  map_generate_floor(struct Map *map, struct Player *player);
void map_render(const struct Map *map, int hero_x, int hero_y);

void run_adventure(struct GameState *state);

#endif /* MAP_H */

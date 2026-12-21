#ifndef ENTITY_H
#define ENTITY_H

#include <stddef.h>

#include "player.h"

/* --- плотность сущностей --- */
#define ENTITIES_AREA_PCT      12  /* % внутренней площади этажа */
#define MIN_ENTITIES_PER_FLOOR 6
#define MAX_ENTITIES_PER_FLOOR 60

/* --- шансы типов сущностей (из 100) --- */
#define SPAWN_RUBBLE_PCT   35   /* обломки: дают Дерево */
#define SPAWN_BLOCKAGE_PCT 25   /* завал: даёт Камень   */
#define SPAWN_MONSTER_PCT  20   /* монстр               */
#define SPAWN_HEAL_PCT     10   /* куст: даёт Аптечку   */
#define SPAWN_FOUNTAIN_PCT 5    /* фонтан               */
#define SPAWN_CRYSTAL_PCT  5    /* кристалл крови       */

/* --- рост сложности с глубиной, % за этаж --- */
#define GROWTH_PCT 15

/* --- базовые параметры сущностей --- */
#define RUBBLE_BASE_HP            3
#define BLOCKAGE_BASE_HP          5
#define MONSTER_BASE_HP           8
#define MONSTER_BASE_ATK          4
#define MONSTER_BASE_DEF          1
#define MONSTER_REWARD_GOLD       15
#define MONSTER_TROPHY_CHANCE_PCT 40

/* --- фонтан и кристалл крови --- */
#define FOUNTAIN_BUFF_VALUE  2
#define CRYSTAL_HP_LOSS_DIV  2
#define CRYSTAL_MAXHP_NUM    11
#define CRYSTAL_MAXHP_DEN    10

enum EntityType {
    ENT_NONE = 0,
    ENT_RUBBLE,     /* обломки        */
    ENT_BLOCKAGE,   /* завал          */
    ENT_MONSTER,    /* монстр         */
    ENT_HEAL,       /* куст           */
    ENT_FOUNTAIN,   /* фонтан         */
    ENT_CRYSTAL     /* кристалл крови */
};

struct Map;   /* заранее сообщаем, что такая структура есть */

struct Entity {
    int  type;
    int  x;
    int  y;
    int  hp;
    int  max_hp;
    int  attack;
    int  defense;
    int  is_alive;
    int  drop_item_id;
};

const char *entity_symbol(int type);
void entity_init(struct Entity *ent, int type, int x, int y, int floor_depth);
int  entities_spawn(struct Map *map, int hero_x, int hero_y, int floor_depth);
int  entities_find_at(const struct Entity *arr, int count, int x, int y);
int  entity_interact(struct Entity *ent, struct Player *player,
                     int floor_depth, int *hero_dead,
                     char *event, size_t event_size);

#endif

#ifndef ENTITY_H
#define ENTITY_H

#include <stddef.h>

/* --- плотность сущностей на этаже --- */
#define ENTITIES_AREA_PCT       12  /* % внутренней площади этажа */
#define MIN_ENTITIES_PER_FLOOR  6
#define MAX_ENTITIES_PER_FLOOR  60

/* --- шансы типов сущностей (из 100) --- */
#define SPAWN_RUBBLE_PCT    35   /* обломки: дают Дерево  */
#define SPAWN_BLOCKAGE_PCT  25   /* завал: даёт Камень    */
#define SPAWN_MONSTER_PCT   20
#define SPAWN_HEAL_PCT      10
#define SPAWN_FOUNTAIN_PCT  5    /* вариант 2: фонтан        */
#define SPAWN_CRYSTAL_PCT   5    /* вариант 2: кристалл      */

/* --- рост сложности с глубиной, % за этаж --- */
#define GROWTH_PCT              15

/* --- базовые параметры сущностей --- */
#define RUBBLE_BASE_HP      3
#define BLOCKAGE_BASE_HP    5
#define MONSTER_BASE_HP     8
#define MONSTER_BASE_ATK    4
#define MONSTER_BASE_DEF    1
#define MONSTER_REWARD_GOLD 15
#define MONSTER_TROPHY_CHANCE_PCT 40

/* --- герой: боевая система --- */
#define START_ATTACK        5
#define START_DEFENSE       2
#define ACTION_STAMINA_COST 2   /* рубка и бой на месте */

/* --- целебный куст --- */
#define HEAL_HP_RESTORE       20
#define HEAL_STAMINA_RESTORE  10

/* --- ВАРИАНТ 2: ФОНТАНЫ И КРИСТАЛЛЫ КРОВИ --- */
#define FOUNTAIN_BUFF_VALUE 2   /* сила эффекта фонтана */
#define CRYSTAL_HP_LOSS_DIV 2   /* отнимается половина текущего HP */
#define CRYSTAL_MAXHP_NUM   11  /* max HP растёт на 10%: *11/10 */
#define CRYSTAL_MAXHP_DEN   10

#define EVENT_MSG_LEN 128

enum EntityType {
    ENT_NONE = 0,
    ENT_RUBBLE,     /* R — обломки, из них добываем Дерево */
    ENT_BLOCKAGE,   /* B — завал, из него добываем Камень  */
    ENT_HEAL,       /* + — целебный куст  */
    ENT_MONSTER,    /* M — враг           */
    ENT_FOUNTAIN,   /* F — фонтан эффектов (вариант 2) */
    ENT_CRYSTAL     /* * — кристалл крови (вариант 2)  */
};

struct Entity {
    enum EntityType type;
    char symbol;        /* 'R', 'B', '+', 'M', 'F', '*' */
    int x, y;
    int hp, max_hp;     /* прочность ресурса или здоровье зверя */
    int attack;         /* урон (0 для мирных объектов) */
    int defense;        /* защита (участвует в формуле урона) */
    int drop_item_id;   /* ID предмета из items.txt */
    int is_alive;       /* 1 — на карте, 0 — уничтожен/собран */
};

struct Map;
struct Player;

/* --- жизненный цикл массива сущностей --- */
int  entities_spawn(struct Map *map, int hero_x, int hero_y);
void entities_free(struct Entity **entities, int *count);

int  entity_find_at(const struct Map *map, int x, int y);
int  entity_scale_value(int base, int floor_depth);

/* Взаимодействие с сущностью.
   Возвращает 1 — герой перемещается на клетку,
   0 — герой остаётся на месте (рубка, бой).
   event — строка «последнего события» для HUD. */
int entity_interact(struct Map *map, struct Entity *ent,
                    struct Player *player, char *event, size_t event_size);

#endif /* ENTITY_H */

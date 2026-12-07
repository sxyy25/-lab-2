#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entity.h"
#include "map.h"
#include "player.h"
#include "utils.h"

static int imin(int a, int b)
{
    return (a < b) ? a : b;
}

/* Рост параметров с глубиной: base * (100 + GROWTH_PCT * (depth-1)) / 100 */
int entity_scale_value(int base, int floor_depth)
{
    return base * (100 + GROWTH_PCT * (floor_depth - 1)) / 100;
}

static int index_at(const struct Entity *arr, int count, int x, int y)
{
    int i = 0;
    for (i = 0; i < count; i++)
        if (arr[i].is_alive && arr[i].x == x && arr[i].y == y)
            return i;
    return -1;
}

int entity_find_at(const struct Map *map, int x, int y)
{
    if (map->entities == NULL)
        return -1;
    return index_at(map->entities, map->entity_count, x, y);
}

static void entity_init(struct Entity *e, enum EntityType type,
                        int x, int y, int depth)
{
    e->type = type;
    e->x = x;
    e->y = y;
    e->attack = 0;
    e->defense = 0;
    e->drop_item_id = 0;
    e->is_alive = 1;

    switch (type) {
    case ENT_RUBBLE:
        e->symbol = CELL_RUBBLE;        /* на карте — R */
        e->max_hp = entity_scale_value(RUBBLE_BASE_HP, depth);
        e->drop_item_id = ITEM_WOOD;    /* Дерево из items.txt */
        break;
    case ENT_BLOCKAGE:
        e->symbol = CELL_BLOCKAGE;      /* на карте — B */
        e->max_hp = entity_scale_value(BLOCKAGE_BASE_HP, depth);
        e->drop_item_id = ITEM_STONE;   /* Камень из items.txt */
        break;
    case ENT_HEAL:
        e->symbol = CELL_HEAL;
        e->max_hp = 1;
        break;
    case ENT_MONSTER:
        e->symbol = CELL_MONSTER;
        e->max_hp = entity_scale_value(MONSTER_BASE_HP, depth);
        e->attack = entity_scale_value(MONSTER_BASE_ATK, depth);
        e->defense = entity_scale_value(MONSTER_BASE_DEF, depth);
        break;
    case ENT_FOUNTAIN:
        e->symbol = CELL_FOUNTAIN;
        e->max_hp = 1;
        break;
    case ENT_CRYSTAL:
        e->symbol = CELL_CRYSTAL;
        e->max_hp = 1;
        break;
    default:
        e->symbol = '?';
        break;
    }
    e->hp = e->max_hp;
}

int entities_spawn(struct Map *map, int hero_x, int hero_y)
{
    int area = (map->width - 2) * (map->height - 2);
    int count = 0;
    int placed = 0;
    int tries = 0;
    int depth = map->floors_passed + 1;
    struct Entity *arr = NULL;

    count = area * ENTITIES_AREA_PCT / 100;
    if (count < MIN_ENTITIES_PER_FLOOR)
        count = MIN_ENTITIES_PER_FLOOR;
    if (count > MAX_ENTITIES_PER_FLOOR)
        count = MAX_ENTITIES_PER_FLOOR;

    arr = (struct Entity *)malloc((size_t)count * sizeof(struct Entity));
    if (arr == NULL) {
        printf("Ошибка: не удалось выделить память под сущности!\n");
        return 0;
    }

    while (placed < count && tries < count * 200) {
        int x = 1 + rand() % (map->width - 2);
        int y = 1 + rand() % (map->height - 2);
        int roll = 0;
        enum EntityType type;

        tries++;
        if (map->cells[y][x] != CELL_EMPTY)
            continue;
        if (x == hero_x && y == hero_y)
            continue;
        if (index_at(arr, placed, x, y) != -1)
            continue;

        roll = rand() % 100;
        if (roll < SPAWN_RUBBLE_PCT)
            type = ENT_RUBBLE;
        else if (roll < SPAWN_RUBBLE_PCT + SPAWN_BLOCKAGE_PCT)
            type = ENT_BLOCKAGE;
        else if (roll < SPAWN_RUBBLE_PCT + SPAWN_BLOCKAGE_PCT
                       + SPAWN_MONSTER_PCT)
            type = ENT_MONSTER;
        else if (roll < SPAWN_RUBBLE_PCT + SPAWN_BLOCKAGE_PCT
                       + SPAWN_MONSTER_PCT + SPAWN_HEAL_PCT)
            type = ENT_HEAL;
        else if (roll < SPAWN_RUBBLE_PCT + SPAWN_BLOCKAGE_PCT
                       + SPAWN_MONSTER_PCT + SPAWN_HEAL_PCT
                       + SPAWN_FOUNTAIN_PCT)
            type = ENT_FOUNTAIN;
        else
            type = ENT_CRYSTAL;

        entity_init(&arr[placed], type, x, y, depth);
        placed++;
    }

    map->entities = arr;
    map->entity_count = placed;
    return placed;
}

void entities_free(struct Entity **entities, int *count)
{
    if (entities == NULL || *entities == NULL)
        return;

    printf("Память массива сущностей по адресу %p освобождена\n",
           (void *)*entities);
    free(*entities);
    *entities = NULL;
    if (count != NULL)
        *count = 0;
}

/* ---------- взаимодействия ---------- */

static void chop_resource(struct Entity *ent, struct Player *player,
                          char *event, size_t event_size)
{
    int dmg = player_effective_attack(player);

    ent->hp -= dmg;
    if (ent->hp <= 0) {
        ent->is_alive = 0;
        if (player_add_item(player, ent->drop_item_id))
            snprintf(event, event_size,
                     "Вы разобрали объект и получили: %s!",
                     item_name_by_id(ent->drop_item_id));
        else
            snprintf(event, event_size,
                     "Рюкзак полон! Ресурс пропал впустую.");
    } else {
        snprintf(event, event_size,
                 "Удар по %c: нанесено %d, прочность %d/%d",
                 ent->symbol, dmg, ent->hp, ent->max_hp);
    }
}

static void collect_heal(struct Entity *ent, struct Player *player,
                         char *event, size_t event_size)
{
    int hp_before = player->hp;
    int st_before = player->stamina;

    player->hp = imin(player->hp + HEAL_HP_RESTORE, player->max_hp);
    player->stamina = imin(player->stamina + HEAL_STAMINA_RESTORE,
                           player->max_stamina);
    ent->is_alive = 0;
    snprintf(event, event_size,
             "Целебный куст! +%d HP, +%d выносливости",
             player->hp - hp_before, player->stamina - st_before);
}

static void battle_monster(struct Map *map, struct Entity *ent,
                           struct Player *player,
                           char *event, size_t event_size)
{
    int depth = map->floors_passed + 1;
    int dmg = 0;
    int mdmg = 0;

    /* удар героя */
    dmg = player_effective_attack(player) - (ent->defense / 2);
    if (dmg < 1)
        dmg = 1;
    ent->hp -= dmg;

    if (ent->hp <= 0) {
        int gold = MONSTER_REWARD_GOLD * depth;
        ent->is_alive = 0;
        player->gold += gold;

        if (rand() % 100 < MONSTER_TROPHY_CHANCE_PCT) {
            int trophy = ITEM_WOOD
                       + rand() % (ITEM_WHEAT - ITEM_WOOD + 1);
            if (player_add_item(player, trophy))
                snprintf(event, event_size,
                         "Монстр повержен! +%d золота. Трофей: %s",
                         gold, item_name_by_id(trophy));
            else
                snprintf(event, event_size,
                         "Монстр повержен! +%d золота. Рюкзак полон, "
                         "трофей пропал.", gold);
        } else {
            snprintf(event, event_size,
                     "Монстр повержен! +%d золота", gold);
        }
        return;
    }

    /* монстр отвечает, пока жив */
    mdmg = ent->attack - (player_effective_defense(player) / 2);
    if (mdmg < 1)
        mdmg = 1;
    player->hp -= mdmg;

    snprintf(event, event_size,
             "Бой! Урон монстру: %d (его HP %d/%d), вы получили %d урона",
             dmg, ent->hp, ent->max_hp, mdmg);
}

static void drink_fountain(struct Entity *ent, struct Player *player,
                           char *event, size_t event_size)
{
    const char *desc = "";
    int ba = 0;
    int bd = 0;

    switch (rand() % 4) {
    case 0: ba = FOUNTAIN_BUFF_VALUE;   desc = "+Атака";  break;
    case 1: ba = -FOUNTAIN_BUFF_VALUE;  desc = "-Атака";  break;
    case 2: bd = FOUNTAIN_BUFF_VALUE;   desc = "+Защита"; break;
    default: bd = -FOUNTAIN_BUFF_VALUE; desc = "-Защита"; break;
    }

    player->buff_attack += ba;
    player->buff_defense += bd;
    ent->is_alive = 0;

    snprintf(event, event_size,
             "Фонтан! Эффект до конца этажа: %s (атака %d, защита %d)",
             desc, player_effective_attack(player),
             player_effective_defense(player));
}

static void touch_crystal(struct Entity *ent, struct Player *player,
                          char *event, size_t event_size)
{
    int loss = player->hp / CRYSTAL_HP_LOSS_DIV;
    int old_max = player->max_hp;

    player->hp -= loss;
    player->max_hp = player->max_hp * CRYSTAL_MAXHP_NUM / CRYSTAL_MAXHP_DEN;
    if (player->max_hp <= old_max)
        player->max_hp = old_max + 1; /* страховка от округления вниз */
    ent->is_alive = 0;

    snprintf(event, event_size,
             "Кристалл крови! Потеряно %d HP, но max HP вырос до %d",
             loss, player->max_hp);
}

int entity_interact(struct Map *map, struct Entity *ent,
                    struct Player *player, char *event, size_t event_size)
{
    switch (ent->type) {
    case ENT_RUBBLE:
    case ENT_BLOCKAGE:
        chop_resource(ent, player, event, event_size);
        return 0;

    case ENT_HEAL:
        collect_heal(ent, player, event, event_size);
        return 1;

    case ENT_MONSTER:
        battle_monster(map, ent, player, event, event_size);
        return 0;

    case ENT_FOUNTAIN:
        drink_fountain(ent, player, event, event_size);
        return 1;

    case ENT_CRYSTAL:
        touch_crystal(ent, player, event, event_size);
        return 1;

    default:
        snprintf(event, event_size, "Ничего не произошло.");
        return 0;
    }
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "entity.h"
#include "map.h"

/* ==================== вспомогательные функции ==================== */

const char *entity_symbol(int type)
{
    switch (type) {
    case ENT_RUBBLE:   return "r";
    case ENT_BLOCKAGE: return "b";
    case ENT_MONSTER:  return "M";
    case ENT_HEAL:     return "+";
    case ENT_FOUNTAIN: return "F";
    case ENT_CRYSTAL:  return "C";
    default:           return " ";
    }
}

int entities_find_at(const struct Entity *arr, int count, int x, int y)
{
    int i;

    for (i = 0; i < count; i++) {
        if (arr[i].is_alive && arr[i].x == x && arr[i].y == y)
            return i;
    }
    return -1;
}

int entity_scale_value(int base, int floor_depth)
{
    int value = base;
    int i;

    for (i = 1; i < floor_depth; i++)
        value = value * (100 + GROWTH_PCT) / 100;
    return value;
}

void entity_init(struct Entity *ent, int type, int x, int y, int floor_depth)
{
    ent->type = type;
    ent->x = x;
    ent->y = y;
    ent->attack = 0;
    ent->defense = 0;
    ent->drop_item_id = ITEM_NONE;
    ent->is_alive = 1;

    switch (type) {
    case ENT_RUBBLE:
        ent->max_hp = entity_scale_value(RUBBLE_BASE_HP, floor_depth);
        ent->drop_item_id = ITEM_TREE;
        break;
    case ENT_BLOCKAGE:
        ent->max_hp = entity_scale_value(BLOCKAGE_BASE_HP, floor_depth);
        ent->drop_item_id = ITEM_STONE;
        break;
    case ENT_MONSTER:
        ent->max_hp = entity_scale_value(MONSTER_BASE_HP, floor_depth);
        ent->attack = entity_scale_value(MONSTER_BASE_ATK, floor_depth);
        ent->defense = entity_scale_value(MONSTER_BASE_DEF, floor_depth);
        ent->drop_item_id = ITEM_TROPHY;
        break;
    default: /* куст, фонтан, кристалл */
        ent->max_hp = 1;
        break;
    }
    ent->hp = ent->max_hp;
}

/* ==================== действия с сущностями ==================== */

/* рубка обломков и завалов */
static void chop_resource(struct Entity *ent, struct Player *player,
                          char *event, size_t event_size)
{
    int dmg = player_effective_attack(player) - ent->defense / 2;

    if (dmg < 1)
        dmg = 1;
    ent->hp -= dmg;
    stats_update_damage(player, dmg, 0);

    if (ent->hp <= 0) {
        ent->is_alive = 0;
        player_add_item(player, ent->drop_item_id);
        stats_add_resource(player);
        snprintf(event, event_size, "Разрушено! Добыто: %s",
                 item_name_by_id(ent->drop_item_id));
    } else {
        snprintf(event, event_size,
                 "Вы рубите, у препятствия осталось %d HP", ent->hp);
    }
}

/* бой с монстром */
static void fight_monster(struct Entity *ent, struct Player *player,
                          int floor_depth, int *hero_dead,
                          char *event, size_t event_size)
{
    int dmg = player_effective_attack(player) - ent->defense / 2;
    int mdmg = ent->attack - player_effective_defense(player) / 2;

    if (dmg < 1)
        dmg = 1;
    if (mdmg < 1)
        mdmg = 1;

    ent->hp -= dmg;

    if (ent->hp <= 0) {
        ent->is_alive = 0;
        stats_add_kill(player);
        stats_update_damage(player, dmg, 0);
        player->gold += MONSTER_REWARD_GOLD * floor_depth;
        snprintf(event, event_size,
                 "Монстр повержен! +%d золота (всего: %d)",
                 MONSTER_REWARD_GOLD * floor_depth, player->gold);

        if (rand() % 100 < MONSTER_TROPHY_CHANCE_PCT)
            player_add_item(player, ITEM_TROPHY);
        return;
    }

    /* монстр выжил - отвечает ударом */
    player->hp -= mdmg;
    stats_update_damage(player, dmg, mdmg);
    if (player->hp <= 0) {
        player->hp = 0;
        *hero_dead = 1;
    }
    snprintf(event, event_size,
             "Бой! Вы нанесли %d, монстр ответил на %d (HP врага: %d)",
             dmg, mdmg, ent->hp);
}

/* куст с аптечкой */
static void pick_heal(struct Entity *ent, struct Player *player,
                      char *event, size_t event_size)
{
    (void)ent;
    player_add_item(player, ITEM_POTION);
    stats_add_potion(player);
    snprintf(event, event_size, "Собрана аптечка из целебного куста!");
}

/* фонтан: случайный бафф или дебафф до конца этажа */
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

/* кристалл крови: -половина HP сейчас, +10% макс. HP навсегда */
static void touch_crystal(struct Entity *ent, struct Player *player,
                          char *event, size_t event_size)
{
    int loss = player->hp / CRYSTAL_HP_LOSS_DIV;
    int old_max = player->max_hp;

    if (loss < 1)
        loss = 1;
    if (loss >= player->hp)
        loss = player->hp - 1;
    if (loss < 1)
        loss = 0; /* оставался 1 HP - кристалл сжалился */

    player->hp -= loss;
    player->max_hp = player->max_hp * CRYSTAL_MAXHP_NUM / CRYSTAL_MAXHP_DEN;

    if (player->max_hp <= old_max)
        player->max_hp = old_max + 1; /* страховка от округления вниз */

    ent->is_alive = 0;

    snprintf(event, event_size,
             "Кристалл крови! Потеряно %d HP, но макс. HP выросло до %d",
             loss, player->max_hp);
}

/* диспетчер: возвращает 1, если герой должен шагнуть на клетку */
int entity_interact(struct Entity *ent, struct Player *player,
                    int floor_depth, int *hero_dead,
                    char *event, size_t event_size)
{
    switch (ent->type) {
    case ENT_RUBBLE:
    case ENT_BLOCKAGE:
        chop_resource(ent, player, event, event_size);
        return 0;
    case ENT_MONSTER:
        fight_monster(ent, player, floor_depth, hero_dead, event, event_size);
        return 0;
    case ENT_HEAL:
        pick_heal(ent, player, event, event_size);
        return 1;
    case ENT_FOUNTAIN:
        drink_fountain(ent, player, event, event_size);
        return 1;
    case ENT_CRYSTAL:
        touch_crystal(ent, player, event, event_size);
        return 1;
    default:
        return 0;
    }
}

/* ==================== спавн сущностей на этаже ==================== */

int entities_spawn(struct Map *map, int hero_x, int hero_y, int floor_depth)
{
    int area = (map->width - 2) * (map->height - 2);
    int count, placed = 0, tries = 0;

    count = area * ENTITIES_AREA_PCT / 100;
    if (count < MIN_ENTITIES_PER_FLOOR)
        count = MIN_ENTITIES_PER_FLOOR;
    if (count > MAX_ENTITIES_PER_FLOOR)
        count = MAX_ENTITIES_PER_FLOOR;

    map->entities = calloc(MAX_ENTITIES_PER_FLOOR, sizeof(struct Entity));
    if (map->entities == NULL)
        return 0;
    map->entity_count = 0;

    while (placed < count && tries < count * 200) {
        int x = 1 + rand() % (map->width - 2);
        int y = 1 + rand() % (map->height - 2);
        int roll, type;

        tries++;
        if (map->cells[y][x] != CELL_EMPTY)
            continue;                    /* не на стене и не на лестнице */
        if (x == hero_x && y == hero_y)
            continue;                    /* не на герое */
        if (entities_find_at(map->entities, placed, x, y) != -1)
            continue;                    /* не на другой сущности */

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

        entity_init(&map->entities[placed], type, x, y, floor_depth);
        placed++;
        map->entity_count = placed;
    }
    return 1;
}

#ifndef PLAYER_H
#define PLAYER_H

#include <stddef.h>

/* --- герой --- */
#define PLAYER_NAME_LEN  32
#define START_HP         100
#define STAMINA_MAX      20
#define START_GOLD       10
#define START_ATTACK     5
#define START_DEFENSE    2

/* --- экономика похода --- */
#define BASE_GOLD_REWARD      10
#define FLOOR_STAMINA_COST    5
#define INTERACT_STAMINA_COST 2

/* --- игровое время --- */
#define DAY_HOURS         24
#define MORNING_HOUR      8
#define SLEEP_HEAL_VALUE  30

/* --- письмо от старости --- */
#define LETTER_GOLD_CHANCE   50
#define LETTER_ITEM_CHANCE   80
#define LETTER_GOLD_MIN      10
#define LETTER_GOLD_SPREAD   21

/* --- файлы --- */
#define DIARY_FILE "diary.txt"
#define ITEMS_FILE "items.txt"

/* --- инвентарь --- */
#define INVENTORY_SIZE  5
#define ITEM_NAME_LEN   32

enum ItemId {
    ITEM_NONE = 0,
    ITEM_TREE = 1,    /* Дерево         */
    ITEM_STONE = 2,   /* Камень         */
    ITEM_POTION = 3,  /* Аптечка        */
    ITEM_TROPHY = 4   /* Трофей монстра */
};

struct Item {
    int  id;
    char name[ITEM_NAME_LEN];
};

/* --- реликвии --- */
#define RELIC_KINDS_COUNT      3
#define RELIC_SELL_PRICE       25
#define RELIC_FIND_CHANCE_PCT  20
#define RELIC_NAME_LEN         32

#define RING_STEP_COST       2
#define RING_GOLD_MULT       2
#define BOOTS_FLOOR_COST     1
#define TROLL_HEAL_PER_STEP  1

enum RelicEffect {
    RELIC_NONE = 0,
    RELIC_RING_OF_GREED,
    RELIC_SWIFT_BOOTS,
    RELIC_TROLL_STONE
};

struct Relic {
    enum RelicEffect effect;
    char name[RELIC_NAME_LEN];
};

/* --- статистика героя (ЛР 7) --- */
struct Stats {
    int  steps;            /* шагов в походах                 */
    int  resources;        /* добыто ресурсов                 */
    int  potions;          /* собрано аптечек                 */
    int  kills;            /* побеждено монстров              */
    int  max_floor;        /* максимальный достигнутый этаж   */
    int  max_dmg_dealt;    /* макс. урон одним ударом         */
    int  max_dmg_taken;    /* макс. полученный урон           */
    int  best_floor_time;  /* рекорд скорости этажа, сек      */
    long total_play_sec;   /* всего времени в игре, сек       */
};

struct Player {
    char name[PLAYER_NAME_LEN];
    int  hp;
    int  max_hp;
    int  attack;
    int  defense;
    int  gold;
    int  stamina;
    int  buff_attack;    /* баффы этажа - в сохранение не пишутся */
    int  buff_defense;
    int  day;
    int  hour;
    int  x;
    int  y;
    struct Relic relic;
    struct Item  inventory[INVENTORY_SIZE];
    struct Stats stats;
};

/* --- жизнь персонажа --- */
void player_create(struct Player **player);
void player_free(struct Player **player);
void player_print_card(const struct Player *player);
void player_write_diary(const struct Player *player, int res, int kills);
void player_handle_letter(struct Player *player);

/* --- инвентарь --- */
const char *item_name_by_id(int id);
int  player_add_item(struct Player *player, int item_id);
void player_remove_item(struct Player *player, int slot);
void player_show_inventory(const struct Player *player);
void player_find_item(const struct Player *player, const char *part);
void player_put_item_manual(struct Player *player);

/* --- боевая система --- */
int  player_effective_attack(const struct Player *player);
int  player_effective_defense(const struct Player *player);
void player_reset_floor_buffs(struct Player *player);

/* --- реликвии --- */
void relic_generate_random(struct Relic *relic);
const char *relic_name_by_effect(int effect);
const char *relic_description_by_effect(int effect);
void relic_offer_choice(struct Player *player);
int  relic_step_cost(const struct Relic *relic);
int  relic_floor_cost(const struct Relic *relic);
int  relic_gold_multiplier(const struct Relic *relic);
void relic_troll_heal(const struct Relic *relic, struct Player *player);

/* --- статистика --- */
void stats_reset(struct Player *player);
void stats_add_step(struct Player *player);
void stats_add_resource(struct Player *player);
void stats_add_potion(struct Player *player);
void stats_add_kill(struct Player *player);
void stats_update_damage(struct Player *player, int dealt, int taken);
void stats_update_floor_time(struct Player *player, int seconds);
void stats_show(const struct Player *player);

#endif

#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"
#include "entity.h"

/* --- стартовые характеристики --- */
#define START_HP       100
#define START_STAMINA  50
#define START_GOLD     20
/* attack/defense и ACTION_STAMINA_COST описаны в entity.h */

/* =========================================================
   ВАРИАНТ 5 (ЛАБ. 5): АМУЛЕТЫ И РЕЛИКВИИ
   ========================================================= */
enum RelicEffect {
    RELIC_NONE = 0,
    RELIC_RING_OF_GREED,   /* Кольцо жадности  */
    RELIC_SWIFT_BOOTS,     /* Сапоги-скороходы */
    RELIC_TROLL_STONE      /* Камень тролля    */
};

#define RELIC_KINDS_COUNT      3
#define RELIC_SELL_PRICE       25
#define RELIC_FIND_CHANCE_PCT  20
#define RELIC_NAME_LEN         32

#define RING_STEP_COST       2
#define RING_GOLD_MULT       2
#define BOOTS_FLOOR_COST     1
#define TROLL_HEAL_PER_STEP  1

struct Relic {
    enum RelicEffect effect;
    char name[RELIC_NAME_LEN];
};

/* --- структура персонажа --- */
struct Player {
    char name[MAX_FARMER_NAME];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int x, y;
    int inventory[INVENTORY_SIZE];
    struct Relic relic;
    /* --- лаб. 6: боевые параметры --- */
    int attack;         /* базовая сила удара/добычи */
    int defense;        /* базовая защита */
    int buff_attack;    /* эффект фонтана, до конца этажа */
    int buff_defense;
};

/* --- игровое состояние --- */
struct GameState {
    int day;
    int hour;
    struct Player *player;
};

/* --- жизненный цикл --- */
struct Player *player_create(void);
void player_free(struct Player **player);

/* --- карточка, инвентарь, дневник --- */
void player_print_card(const struct Player *player, int day, int hour,
                       const char item_names[][MAX_NAME_LEN]);
void player_print_inventory(const struct Player *player,
                            const char item_names[][MAX_NAME_LEN]);
void player_invert_inventory(struct Player *player);
int  player_find_item_id_by_name(const char item_names[][MAX_NAME_LEN],
                                 const char *target_name);
void player_write_diary(const struct Player *player, int day, int hour,
                        const char item_names[][MAX_NAME_LEN]);
int  player_add_item(struct Player *player, int item_id);

/* --- боевые параметры и эффекты фонтана --- */
int  player_effective_attack(const struct Player *player);
int  player_effective_defense(const struct Player *player);
void player_reset_floor_buffs(struct Player *player);

/* --- журнал похода (лаб. 6) --- */
void adventure_log_to_diary(const struct Player *player, int day,
                            int floor_depth, int resources_mined,
                            int monsters_defeated);

/* --- реликвии --- */
const char *relic_name_by_effect(enum RelicEffect effect);
const char *relic_description_by_effect(enum RelicEffect effect);
void relic_generate_random(struct Relic *relic);
void relic_offer_choice(struct Player *player);
int  relic_step_cost(const struct Relic *relic);
int  relic_floor_cost(const struct Relic *relic);
int  relic_gold_multiplier(const struct Relic *relic);
void relic_troll_heal(const struct Relic *relic, struct Player *player);

#endif /* PLAYER_H */

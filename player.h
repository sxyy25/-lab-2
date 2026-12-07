#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

/* --- стартовые характеристики --- */
#define START_HP       100
#define START_STAMINA  50
#define START_GOLD     20

/* =========================================================
   ВАРИАНТ 5: АМУЛЕТЫ И РЕЛИКВИИ
   ========================================================= */
enum RelicEffect {
    RELIC_NONE = 0,
    RELIC_RING_OF_GREED,   /* Кольцо жадности  */
    RELIC_SWIFT_BOOTS,     /* Сапоги-скороходы */
    RELIC_TROLL_STONE      /* Камень тролля    */
};

#define RELIC_KINDS_COUNT    3    /* сколько видов реликвий (без NONE) */
#define RELIC_SELL_PRICE     25   /* цена продажи находки на месте     */
#define RELIC_FIND_CHANCE_PCT 20  /* шанс найти реликвию на этаже, %   */
#define RELIC_NAME_LEN       32

#define RING_STEP_COST       2    /* шаг с Кольцом жадности */
#define RING_GOLD_MULT       2    /* золото за этаж x2      */
#define BOOTS_FLOOR_COST     1    /* переход этажа с Сапогами */
#define TROLL_HEAL_PER_STEP  1    /* HP за шаг от Камня тролля */

struct Relic {
    enum RelicEffect effect;
    char name[RELIC_NAME_LEN];
};

/* --- структура персонажа (лаб. 5) --- */
struct Player {
    char name[MAX_FARMER_NAME];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int x, y;                    /* координаты на карте приключения */
    int inventory[INVENTORY_SIZE];
    struct Relic relic;          /* слот под один активный талисман */
};

/* --- игровое состояние (время мира + указатель на героя) --- */
struct GameState {
    int day;
    int hour;
    struct Player *player;
};

/* --- жизненный цикл героя --- */
struct Player *player_create(void);
void player_free(struct Player **player);

/* --- карточка и инвентарь --- */
void player_print_card(const struct Player *player, int day, int hour,
                       const char item_names[][MAX_NAME_LEN]);
void player_print_inventory(const struct Player *player,
                            const char item_names[][MAX_NAME_LEN]);
void player_invert_inventory(struct Player *player);
int  player_find_item_id_by_name(const char item_names[][MAX_NAME_LEN],
                                 const char *target_name);
void player_write_diary(const struct Player *player, int day, int hour,
                        const char item_names[][MAX_NAME_LEN]);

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

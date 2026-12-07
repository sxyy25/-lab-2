#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "player.h"

/* ================= жизненный цикл ================= */

struct Player *player_create(void)
{
    struct Player *p = (struct Player *)malloc(sizeof(struct Player));
    int i = 0;

    if (p == NULL) {
        printf("Ошибка: не удалось выделить память под персонажа!\n");
        return NULL;
    }

    read_string_safe("Как зовут вашего героя? ", p->name, sizeof(p->name));
    if (p->name[0] == '\0')
        strcpy(p->name, "Фермер");

    p->max_hp = START_HP;
    p->hp = START_HP;
    p->max_stamina = START_STAMINA;
    p->stamina = START_STAMINA;
    p->gold = START_GOLD;
    p->x = 0;
    p->y = 0;

    /* лаб. 6: боевые параметры */
    p->attack = START_ATTACK;
    p->defense = START_DEFENSE;
    p->buff_attack = 0;
    p->buff_defense = 0;

    p->relic.effect = RELIC_NONE;
    p->relic.name[0] = '\0';

    /* стартовый инвентарь */
    p->inventory[0] = ITEM_WOOD;
    p->inventory[1] = ITEM_STONE;
    p->inventory[2] = ITEM_AXE;
    p->inventory[3] = ITEM_APPLE;
    for (i = 4; i < INVENTORY_SIZE; i++)
        p->inventory[i] = ITEM_EMPTY;

    printf("Персонаж \"%s\" создан! Память выделена по адресу %p\n",
           p->name, (void *)p);
    return p;
}

void player_free(struct Player **player)
{
    if (player == NULL || *player == NULL)
        return;

    printf("Память структуры по адресу %p освобождена\n", (void *)*player);
    free(*player);
    *player = NULL;
}

/* ================= карточка и инвентарь ================= */

void player_print_card(const struct Player *player, int day, int hour,
                       const char item_names[][MAX_NAME_LEN])
{
    int i = 0;
    int id = 0;

    printf("\n=== Карточка персонажа ===\n");
    printf("Имя:          %s\n", player->name);
    printf("Здоровье:     %d/%d\n", player->hp, player->max_hp);
    printf("Выносливость: %d/%d\n", player->stamina, player->max_stamina);
    printf("Золото:       %d\n", player->gold);
    printf("Атака/Защита: %d/%d (+%d/%d от фонтана)\n",
           player->attack, player->defense,
           player->buff_attack, player->buff_defense);

    if (player->relic.effect == RELIC_NONE)
        printf("Талисман:     нет\n");
    else
        printf("Талисман:     %s (%s)\n", player->relic.name,
               relic_description_by_effect(player->relic.effect));

    printf("Дата:         День %d, %02d:00\n", day, hour);
    printf("--- Инвентарь ---\n");
    for (i = 0; i < INVENTORY_SIZE; i++) {
        id = player->inventory[i];
        printf("Слот %d: [%d] (%s)\n", i, id, item_name_by_id(id));
    }
}

void player_print_inventory(const struct Player *player,
                            const char item_names[][MAX_NAME_LEN])
{
    int i = 0;
    int id = 0;

    for (i = 0; i < INVENTORY_SIZE; i++) {
        id = player->inventory[i];
        printf("Слот %d: [%d] (%s)\n", i, id, item_name_by_id(id));
    }
}

void player_invert_inventory(struct Player *player)
{
    int left = 0;
    int right = INVENTORY_SIZE - 1;
    int temp = 0;

    while (left < right) {
        temp = player->inventory[left];
        player->inventory[left] = player->inventory[right];
        player->inventory[right] = temp;
        left++;
        right--;
    }
}

int player_find_item_id_by_name(const char item_names[][MAX_NAME_LEN],
                                const char *target_name)
{
    int i = 0;

    for (i = 0; i < MAX_ITEMS; i++)
        if (strcmp(item_names[i], target_name) == 0)
            return i;
    return -1;
}

void player_write_diary(const struct Player *player, int day, int hour,
                        const char item_names[][MAX_NAME_LEN])
{
    FILE *file = fopen(DIARY_FILE, "a");
    int i = 0;

    if (file == NULL) {
        printf("Ошибка: не удалось открыть файл %s!\n", DIARY_FILE);
        return;
    }

    fprintf(file, "--- Запись в дневник ---\n");
    fprintf(file, "Герой: %s\n", player->name);
    fprintf(file, "Дата: День %d, Время %02d:00\n", day, hour);
    fprintf(file, "Золото: %d\n", player->gold);
    if (player->relic.effect != RELIC_NONE)
        fprintf(file, "Талисман: %s\n", player->relic.name);
    fprintf(file, "Содержимое рюкзака:\n");
    for (i = 0; i < INVENTORY_SIZE; i++)
        fprintf(file, "Слот %d: %s\n", i,
                item_name_by_id(player->inventory[i]));
    fprintf(file, "------------------------\n\n");

    fclose(file);
}

/* ================= лаб. 6: боевые параметры ================= */

int player_effective_attack(const struct Player *player)
{
    return player->attack + player->buff_attack;
}

int player_effective_defense(const struct Player *player)
{
    return player->defense + player->buff_defense;
}

void player_reset_floor_buffs(struct Player *player)
{
    player->buff_attack = 0;
    player->buff_defense = 0;
}

/* Первый свободный слот (равный 0 = ITEM_EMPTY). 1 — успех, 0 — рюкзак полон */
int player_add_item(struct Player *player, int item_id)
{
    int i = 0;

    for (i = 0; i < INVENTORY_SIZE; i++)
        if (player->inventory[i] == ITEM_EMPTY) {
            player->inventory[i] = item_id;
            return 1;
        }
    return 0;
}

/* --- журнал походов: дозапись отчёта в diary.txt --- */
void adventure_log_to_diary(const struct Player *player, int day,
                            int floor_depth, int resources_mined,
                            int monsters_defeated)
{
    FILE *file = fopen(DIARY_FILE, "a");

    if (file == NULL) {
        printf("Ошибка: не удалось открыть файл %s!\n", DIARY_FILE);
        return;
    }

    fprintf(file, "--- Отчёт о вылазке ---\n");
    fprintf(file, "Герой: %s | День %d | Этаж: %d\n",
            player->name, day, floor_depth);
    fprintf(file, "Добыто ресурсов: %d | Побеждено монстров: %d\n",
            resources_mined, monsters_defeated);
    fprintf(file, "Золото после похода: %d\n", player->gold);
    fprintf(file, "------------------------\n\n");
    fclose(file);
}

/* ================= реликвии (вариант 5 лаб. 5) ================= */

const char *relic_name_by_effect(enum RelicEffect effect)
{
    switch (effect) {
    case RELIC_RING_OF_GREED: return "Кольцо жадности";
    case RELIC_SWIFT_BOOTS:   return "Сапоги-скороходы";
    case RELIC_TROLL_STONE:   return "Камень тролля";
    default:                  return "нет";
    }
}

const char *relic_description_by_effect(enum RelicEffect effect)
{
    switch (effect) {
    case RELIC_RING_OF_GREED:
        return "золото за этаж x2, но шаг тратит 2 выносливости";
    case RELIC_SWIFT_BOOTS:
        return "переход на этаж тратит 1 выносливость вместо 5";
    case RELIC_TROLL_STONE:
        return "каждый шаг восстанавливает 1 HP";
    default:
        return "";
    }
}

void relic_generate_random(struct Relic *relic)
{
    relic->effect = (enum RelicEffect)
        (RELIC_RING_OF_GREED + rand() % RELIC_KINDS_COUNT);
    strcpy(relic->name, relic_name_by_effect(relic->effect));
}

void relic_offer_choice(struct Player *player)
{
    struct Relic found;
    int choice = 0;

    relic_generate_random(&found);

    printf("\n*** Находка! Вы нашли реликвию: %s ***\n", found.name);
    printf("Эффект: %s\n", relic_description_by_effect(found.effect));
    if (player->relic.effect == RELIC_NONE)
        printf("Сейчас талисмана у вас нет.\n");
    else
        printf("Сейчас надет талисман: %s (пропадёт при замене).\n",
               player->relic.name);
    printf("1 - Надеть находку (старый талисман пропадёт)\n");
    printf("2 - Продать на месте за %d золота\n", RELIC_SELL_PRICE);

    choice = read_int_safe("Ваш выбор: ", 1, 2);

    if (choice == 1) {
        if (player->relic.effect != RELIC_NONE)
            printf("Талисман \"%s\" потерян.\n", player->relic.name);
        player->relic = found;
        printf("Вы надели \"%s\".\n", found.name);
    } else {
        player->gold += RELIC_SELL_PRICE;
        printf("Реликвия продана на месте. +%d золота (всего: %d).\n",
               RELIC_SELL_PRICE, player->gold);
    }
}

int relic_step_cost(const struct Relic *relic)
{
    if (relic->effect == RELIC_RING_OF_GREED)
        return RING_STEP_COST;
    return 1;
}

int relic_floor_cost(const struct Relic *relic)
{
    if (relic->effect == RELIC_SWIFT_BOOTS)
        return BOOTS_FLOOR_COST;
    return 5;
}

int relic_gold_multiplier(const struct Relic *relic)
{
    if (relic->effect == RELIC_RING_OF_GREED)
        return RING_GOLD_MULT;
    return 1;
}

void relic_troll_heal(const struct Relic *relic, struct Player *player)
{
    if (relic->effect == RELIC_TROLL_STONE && player->hp < player->max_hp)
        player->hp += TROLL_HEAL_PER_STEP;
}

int relic_floor_cost(const struct Relic *relic)
{
    if (relic->effect == RELIC_SWIFT_BOOTS)
        return BOOTS_FLOOR_COST;
    return 5;
}

int relic_gold_multiplier(const struct Relic *relic)
{
    if (relic->effect == RELIC_RING_OF_GREED)
        return RING_GOLD_MULT;
    return 1;
}

void relic_troll_heal(const struct Relic *relic, struct Player *player)
{
    if (relic->effect == RELIC_TROLL_STONE && player->hp < player->max_hp)
        player->hp += TROLL_HEAL_PER_STEP;
}

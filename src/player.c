#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "player.h"
#include "utils.h"

/* ==================== жизнь персонажа ==================== */

void player_create(struct Player **player)
{
    struct Player *p = malloc(sizeof(struct Player));
    int i;

    if (p == NULL) {
        printf("Ошибка: не хватило памяти под персонажа!\n");
        return;
    }

    read_line_safe("Введите имя героя: ", p->name, PLAYER_NAME_LEN);

    p->hp = START_HP;
    p->max_hp = START_HP;
    p->attack = START_ATTACK;
    p->defense = START_DEFENSE;
    p->gold = START_GOLD;
    p->stamina = STAMINA_MAX;
    p->buff_attack = 0;
    p->buff_defense = 0;
    p->day = 1;
    p->hour = MORNING_HOUR;
    p->x = 0;
    p->y = 0;

    p->relic.effect = RELIC_NONE;
    p->relic.name[0] = '\0';

    for (i = 0; i < INVENTORY_SIZE; i++) {
        p->inventory[i].id = ITEM_NONE;
        p->inventory[i].name[0] = '\0';
    }

    stats_reset(p);   /* новый герой - статистика с нуля */

    *player = p;
    printf("Персонаж \"%s\" создан! Добро пожаловать на ферму!\n", p->name);
}

void player_free(struct Player **player)
{
    if (player == NULL || *player == NULL)
        return;

    /* итоговая статистика печатается перед очищением памяти */
    printf("\n=== Итоговая статистика героя \"%s\" ===\n", (*player)->name);
    stats_show(*player);

    printf("Память структуры по адресу %p освобождена\n", (void *)*player);
    free(*player);
    *player = NULL;
}

void player_print_card(const struct Player *player)
{
    printf("\n=== Карточка персонажа ===\n");
    printf("Имя: %s\n", player->name);
    printf("HP: %d/%d\n", player->hp, player->max_hp);
    printf("Атака: %d (эфф. %d) | Защита: %d (эфф. %d)\n",
           player->attack, player_effective_attack(player),
           player->defense, player_effective_defense(player));
    printf("Золото: %d | Выносливость: %d/%d\n",
           player->gold, player->stamina, STAMINA_MAX);
    printf("Время: День %d, %02d:00\n", player->day, player->hour);
    printf("Реликвия: %s\n",
           player->relic.effect == RELIC_NONE ? "нет" : player->relic.name);
    printf("Эффект: %s\n", relic_description_by_effect(player->relic.effect));
}

void player_write_diary(const struct Player *player, int res, int kills)
{
    FILE *f = fopen(DIARY_FILE, "a");
    int i;

    if (f == NULL) {
        printf("Ошибка: не удалось открыть diary.txt для записи!\n");
        return;
    }

    fprintf(f, "День %d, %02d:00\n", player->day, player->hour);
    fprintf(f, "Герой: %s | Золото: %d | HP: %d/%d | Выносливость: %d\n",
            player->name, player->gold, player->hp, player->max_hp,
            player->stamina);
    fprintf(f, "Реликвия: %s\n",
            player->relic.effect == RELIC_NONE ? "нет" : player->relic.name);
    fprintf(f, "Рюкзак: ");
    for (i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i].id != ITEM_NONE)
            fprintf(f, "[%s] ", player->inventory[i].name);
    }
    fprintf(f, "\n---\n");

    fclose(f);
    printf("Отчёт о вылазке записан в diary.txt (ресурсы: %d, монстров: %d)\n",
           res, kills);
}

void player_handle_letter(struct Player *player)
{
    int roll = rand() % 100;

    printf("\nВы вскрываете письмо от старости...\n");
    if (roll < LETTER_GOLD_CHANCE) {
        int gift = LETTER_GOLD_MIN + rand() % LETTER_GOLD_SPREAD;

        player->gold += gift;
        printf("Дальний родственник прислал %d золота! Теперь у вас %d.\n",
               gift, player->gold);
    } else if (roll < LETTER_ITEM_CHANCE) {
        if (player_add_item(player, ITEM_POTION))
            printf("В конверте аккуратно свёрнута аптечка!\n");
    } else {
        printf("Внутри только рекламные листовки о семенах. Обидно!\n");
    }
}

/* ==================== инвентарь ==================== */

const char *item_name_by_id(int id)
{
    switch (id) {
    case ITEM_TREE:   return "Дерево";
    case ITEM_STONE:  return "Камень";
    case ITEM_POTION: return "Аптечка";
    case ITEM_TROPHY: return "Трофей монстра";
    default:          return "???";
    }
}

int player_add_item(struct Player *player, int item_id)
{
    int i;

    for (i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i].id == ITEM_NONE) {
            player->inventory[i].id = item_id;
            strcpy(player->inventory[i].name, item_name_by_id(item_id));
            printf("В рюкзак положен предмет: %s\n",
                   player->inventory[i].name);
            return 1;
        }
    }
    printf("Рюкзак полон! Предмет \"%s\" потерян.\n",
           item_name_by_id(item_id));
    return 0;
}

void player_remove_item(struct Player *player, int slot)
{
    int i = slot - 1;

    if (player->inventory[i].id == ITEM_NONE) {
        printf("Слот %d и так пуст.\n", slot);
        return;
    }
    printf("Выброшен предмет: %s\n", player->inventory[i].name);
    player->inventory[i].id = ITEM_NONE;
    player->inventory[i].name[0] = '\0';
}

void player_show_inventory(const struct Player *player)
{
    int i;

    printf("\n=== Инвентарь карманов ===\n");
    for (i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i].id == ITEM_NONE)
            printf("Слот %d: [пусто]\n", i + 1);
        else
            printf("Слот %d: %s\n", i + 1, player->inventory[i].name);
    }
}

void player_find_item(const struct Player *player, const char *part)
{
    int i;
    int found = 0;

    for (i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i].id != ITEM_NONE &&
            strstr(player->inventory[i].name, part) != NULL) {
            printf("Найдено в слоте %d: %s\n", i + 1,
                   player->inventory[i].name);
            found = 1;
        }
    }
    if (!found)
        printf("Предметы со словом \"%s\" не найдены.\n", part);
}

/* ручное размещение предмета из каталога items.txt */
void player_put_item_manual(struct Player *player)
{
    FILE *f = fopen(ITEMS_FILE, "r");
    int ids[16];
    char names[16][ITEM_NAME_LEN];
    int count = 0;
    int id, i, choice;

    if (f == NULL) {
        printf("Ошибка: файл %s не найден!\n", ITEMS_FILE);
        return;
    }

    while (count < 16 &&
           fscanf(f, "%d %31[^\n]\n", &id, names[count]) == 2) {
        ids[count] = id;
        count++;
    }
    fclose(f);

    if (count == 0) {
        printf("Ошибка: файл %s пуст или испорчен!\n", ITEMS_FILE);
        return;
    }

    printf("\n=== Каталог предметов (%s) ===\n", ITEMS_FILE);
    for (i = 0; i < count; i++)
        printf("%d. %s\n", i + 1, names[i]);

    choice = read_int_safe("Какой предмет положить: ", 1, count);
    player_add_item(player, ids[choice - 1]);
}

/* ==================== боевая система ==================== */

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

/* ==================== реликвии ==================== */

void relic_generate_random(struct Relic *relic)
{
    relic->effect = (enum RelicEffect)
        (RELIC_RING_OF_GREED + rand() % RELIC_KINDS_COUNT);
    strcpy(relic->name, relic_name_by_effect(relic->effect));
}

const char *relic_name_by_effect(int effect)
{
    switch (effect) {
    case RELIC_RING_OF_GREED: return "Кольцо жадности";
    case RELIC_SWIFT_BOOTS:   return "Сапоги-скороходы";
    case RELIC_TROLL_STONE:   return "Камень тролля";
    default:                  return "нет";
    }
}

const char *relic_description_by_effect(int effect)
{
    switch (effect) {
    case RELIC_RING_OF_GREED:
        return "золото за этаж x2, но шаг стоит 2 выносливости";
    case RELIC_SWIFT_BOOTS:
        return "спуск на этаж стоит 1 выносливость вместо 5";
    case RELIC_TROLL_STONE:
        return "+1 HP за каждый шаг";
    default:
        return "нет эффекта";
    }
}

void relic_offer_choice(struct Player *player)
{
    struct Relic found;
    int choice;

    relic_generate_random(&found);

    printf("\n=== НАЙДЕНА РЕЛИКВИЯ ===\n");
    printf("Талисман: \"%s\"\n", found.name);
    printf("Эффект: %s\n", relic_description_by_effect(found.effect));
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
        printf("Талисман продан за %d золота! Всего: %d\n",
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
    return FLOOR_STAMINA_COST;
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

/* ==================== статистика ==================== */

void stats_reset(struct Player *player)
{
    memset(&player->stats, 0, sizeof(struct Stats));
}

void stats_add_step(struct Player *player)
{
    player->stats.steps++;
}

void stats_add_resource(struct Player *player)
{
    player->stats.resources++;
}

void stats_add_potion(struct Player *player)
{
    player->stats.potions++;
}

void stats_add_kill(struct Player *player)
{
    player->stats.kills++;
}

void stats_update_damage(struct Player *player, int dealt, int taken)
{
    if (dealt > player->stats.max_dmg_dealt)
        player->stats.max_dmg_dealt = dealt;
    if (taken > player->stats.max_dmg_taken)
        player->stats.max_dmg_taken = taken;
}

void stats_update_floor_time(struct Player *player, int seconds)
{
    if (seconds <= 0)
        return;
    if (player->stats.best_floor_time == 0 ||
        seconds < player->stats.best_floor_time) {
        player->stats.best_floor_time = seconds;
        printf("Новый рекорд скорости этажа: %d сек.!\n", seconds);
    }
}

void stats_show(const struct Player *player)
{
    long total = player->stats.total_play_sec;

    printf("\n=== Статистика героя \"%s\" ===\n", player->name);
    printf("Шагов сделано: %d\n", player->stats.steps);
    printf("Ресурсов добыто: %d (из них аптечек: %d)\n",
           player->stats.resources, player->stats.potions);
    printf("Монстров побеждено: %d\n", player->stats.kills);
    printf("Максимальный достигнутый этаж: %d\n", player->stats.max_floor);
    printf("Макс. урон нанесён: %d | макс. получен: %d\n",
           player->stats.max_dmg_dealt, player->stats.max_dmg_taken);
    if (player->stats.best_floor_time > 0)
        printf("Рекорд скорости этажа: %d сек.\n",
               player->stats.best_floor_time);
    else
        printf("Рекорд скорости этажа: пока нет\n");
    printf("Всего времени в игре: %ld сек. (%ld ч. %ld мин.)\n",
           total, total / 3600, (total % 3600) / 60);
}

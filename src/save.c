#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "save.h"

/* ==================== запись ==================== */

int save_write(const struct Player *player, const char *filename)
{
    FILE *f;
    int i;

    if (player == NULL) {
        printf("Сохранять некого: персонаж не создан!\n");
        return 0;
    }

    f = fopen(filename, "w");
    if (f == NULL) {
        printf("Ошибка: файл %s не открылся для записи!\n", filename);
        return 0;
    }

    /* строка 1: имя */
    fprintf(f, "%s\n", player->name);
    /* строка 2: hp max_hp attack defense gold stamina day hour x y */
    fprintf(f, "%d %d %d %d %d %d %d %d %d %d\n",
            player->hp, player->max_hp, player->attack, player->defense,
            player->gold, player->stamina,
            player->day, player->hour, player->x, player->y);
    /* строка 3: реликвия (баффы этажа НЕ сохраняем по заданию) */
    fprintf(f, "%d\n", (int)player->relic.effect);
    /* строка 4: инвентарь */
    for (i = 0; i < INVENTORY_SIZE; i++)
        fprintf(f, "%d ", player->inventory[i].id);
    fprintf(f, "\n");
    /* строка 5: статистика */
    fprintf(f, "%d %d %d %d %d %d %d %d %ld\n",
            player->stats.steps, player->stats.resources,
            player->stats.potions, player->stats.kills,
            player->stats.max_floor, player->stats.max_dmg_dealt,
            player->stats.max_dmg_taken, player->stats.best_floor_time,
            player->stats.total_play_sec);

    fclose(f);
    printf("Сохранено в файл %s\n", filename);
    return 1;
}

/* копия save.txt в save.bak перед перезаписью (вариант ЛР 7) */
void save_backup(void)
{
    FILE *src = fopen(SAVE_FILE, "rb");
    FILE *dst;
    char buf[256];
    size_t n;

    if (src == NULL)
        return; /* сохранения ещё нет - копировать нечего */

    dst = fopen(BACKUP_FILE, "wb");
    if (dst == NULL) {
        fclose(src);
        printf("Ошибка: не удалось создать %s\n", BACKUP_FILE);
        return;
    }

    while ((n = fread(buf, 1, sizeof(buf), src)) > 0)
        fwrite(buf, 1, n, dst);

    fclose(src);
    fclose(dst);
    printf("Старое сохранение скопировано в %s\n", BACKUP_FILE);
}

/* восстановление save.txt из бэкапа (флаг --restore) */
int save_restore_backup(void)
{
    FILE *src = fopen(BACKUP_FILE, "rb");
    FILE *dst;
    char buf[256];
    size_t n;

    if (src == NULL) {
        printf("Бэкап %s не найден - восстанавливать нечего.\n",
               BACKUP_FILE);
        return 0;
    }

    dst = fopen(SAVE_FILE, "wb");
    if (dst == NULL) {
        fclose(src);
        printf("Ошибка: не удалось записать %s\n", SAVE_FILE);
        return 0;
    }

    while ((n = fread(buf, 1, sizeof(buf), src)) > 0)
        fwrite(buf, 1, n, dst);

    fclose(src);
    fclose(dst);
    printf("%s восстановлен из бэкапа %s!\n", SAVE_FILE, BACKUP_FILE);
    return 1;
}

/* ==================== загрузка ==================== */

int save_load(const char *filename, struct Player **player)
{
    FILE *f;
    struct Player *p;
    char name[PLAYER_NAME_LEN];
    int relic, i, ok = 1;

    f = fopen(filename, "r");
    if (f == NULL) {
        printf("Файл сохранения %s не найден!\n", filename);
        return 0;
    }

    p = malloc(sizeof(struct Player));
    if (p == NULL) {
        fclose(f);
        printf("Ошибка: не хватило памяти под персонажа!\n");
        return 0;
    }

    /* строка 1: имя */
    if (fgets(name, PLAYER_NAME_LEN, f) == NULL ||
        name[0] == '\n' || name[0] == '\0') {
        printf("Файл %s повреждён: не удалось прочитать имя!\n", filename);
        ok = 0;
    }

    /* строка 2: десять чисел */
    if (ok && fscanf(f, "%d %d %d %d %d %d %d %d %d %d",
                     &p->hp, &p->max_hp, &p->attack, &p->defense,
                     &p->gold, &p->stamina,
                     &p->day, &p->hour, &p->x, &p->y) != 10) {
        printf("Файл %s повреждён: неверный формат статов!\n", filename);
        ok = 0;
    }
    if (ok && (p->hp < 1 || p->max_hp < 1 || p->attack < 1 ||
               p->defense < 0 || p->gold < 0 || p->stamina < 0 ||
               p->day < 1 || p->hour < 0 || p->hour >= DAY_HOURS)) {
        printf("Файл %s повреждён: нелогичные значения статов!\n", filename);
        ok = 0;
    }

    /* строка 3: реликвия */
    if (ok && fscanf(f, "%d", &relic) != 1) {
        printf("Файл %s повреждён: не удалось прочитать реликвию!\n",
               filename);
        ok = 0;
    }
    if (ok && (relic < 0 || relic > RELIC_KINDS_COUNT)) {
        printf("Файл %s повреждён: неизвестный тип реликвии!\n", filename);
        ok = 0;
    }

    /* строка 4: инвентарь */
    for (i = 0; ok && i < INVENTORY_SIZE; i++) {
        if (fscanf(f, "%d", &p->inventory[i].id) != 1 ||
            p->inventory[i].id < ITEM_NONE ||
            p->inventory[i].id > ITEM_TROPHY) {
            printf("Файл %s повреждён: неверный инвентарь!\n", filename);
            ok = 0;
        }
    }

    /* строка 5: статистика (8 int + 1 long) */
    if (ok && fscanf(f, "%d %d %d %d %d %d %d %d %ld",
                     &p->stats.steps, &p->stats.resources,
                     &p->stats.potions, &p->stats.kills,
                     &p->stats.max_floor, &p->stats.max_dmg_dealt,
                     &p->stats.max_dmg_taken, &p->stats.best_floor_time,
                     &p->stats.total_play_sec) != 9) {
        printf("Файл %s повреждён: неверный формат статистики!\n", filename);
        ok = 0;
    }
    if (ok && (p->stats.steps < 0 || p->stats.resources < 0 ||
               p->stats.potions < 0 || p->stats.kills < 0 ||
               p->stats.max_floor < 0 ||
               p->stats.total_play_sec < 0)) {
        printf("Файл %s повреждён: отрицательные значения статистики!\n",
               filename);
        ok = 0;
    }

    fclose(f);

    if (!ok) {
        free(p);
        printf("Загрузка отменена.\n");
        return 0;
    }

    /* докомпоновка несохраняемых полей */
    p->buff_attack = 0;
    p->buff_defense = 0;
    p->relic.effect = (enum RelicEffect)relic;
    strcpy(p->relic.name, relic_name_by_effect(relic));

    /* имена предметов восстанавливаем по справочнику */
    for (i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i].id == ITEM_NONE)
            p->inventory[i].name[0] = '\0';
        else
            strcpy(p->inventory[i].name,
                   item_name_by_id(p->inventory[i].id));
    }

    *player = p;
    printf("Персонаж \"%s\" загружен из файла %s!\n", p->name, filename);
    return 1;
}

/* прибавляет реальное время текущей сессии к общей статистике */
void stats_commit_session(struct Player *player, time_t *session_start)
{
    long spent = (long)difftime(time(NULL), *session_start);

    if (player == NULL || spent <= 0)
        return;
    player->stats.total_play_sec += spent;
    *session_start = time(NULL);
}

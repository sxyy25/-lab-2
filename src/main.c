#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#include "player.h"
#include "map.h"
#include "save.h"
#include "utils.h"

static void menu_print(void);
static void handle_time_menu(struct Player *player);
static void commit_session_time(struct Player *player, time_t *start);

int main(int argc, char *argv[])
{
    struct Player *player = NULL;
    time_t session_start = time(NULL);
    char cmd[16];
    int choice;

    srand((unsigned)time(NULL));

    /* --- флаг восстановления из бэкапа (вариант ЛР 7) --- */
    if (argc > 1 && strcmp(argv[1], "--restore") == 0) {
        save_restore_backup();
        return 0;
    }

    /* --- быстрая загрузка: ./game save.txt --- */
    if (argc > 1) {
        printf("Загружаем профиль из файла: %s\n", argv[1]);
        if (save_load(argv[1], &player))
            printf("Персонаж \"%s\" готов к приключению!\n", player->name);
        else
            printf("Загрузка не удалась, играем без персонажа.\n");
    }

    while (1) {
        menu_print();

        read_line_safe("Введите действие (0-10 или S/L/P): ",
                       cmd, sizeof(cmd));

        /* буквы S/L/P - сохранение, загрузка, статистика */
        if (toupper((unsigned char)cmd[0]) == 'S' && cmd[1] == '\0') {
            if (player == NULL) {
                printf("Сначала создайте персонажа!\n");
                continue;
            }
            commit_session_time(player, &session_start);
            save_backup();   /* старая версия уезжает в save.bak */
            if (save_write(player, SAVE_FILE))
                printf("Профиль сохранён!\n");
            continue;
        }
        if (toupper((unsigned char)cmd[0]) == 'L' && cmd[1] == '\0') {
            if (player != NULL) {
                printf("Освобождаем текущего персонажа перед загрузкой...\n");
                player_free(&player);
            }
            if (!save_load(SAVE_FILE, &player))
                printf("Загрузка не удалась.\n");
            continue;
        }
        if (toupper((unsigned char)cmd[0]) == 'P' && cmd[1] == '\0') {
            if (player == NULL) {
                printf("Сначала создайте персонажа!\n");
                continue;
            }
            commit_session_time(player, &session_start);
            stats_show(player);
            continue;
        }

        /* обычные пункты меню 0-10 */
        if (cmd[0] < '0' || cmd[0] > '9' || cmd[1] != '\0') {
            printf("Неизвестная команда! Введите число 0-10 или S/L/P.\n");
            continue;
        }
        choice = atoi(cmd);

        if (choice == 0) {
            commit_session_time(player, &session_start);
            if (player != NULL) {
                printf("\nДо встречи! Прощальные итоги:\n");
                player_free(&player);
            }
            printf("Память освобождена, программа завершена.\n");
            break;
        } else if (choice == 1) {
            if (player != NULL) {
                printf("Пересоздание: старый герой удаляется.\n");
                player_free(&player);
            }
            player_create(&player);
        } else if (choice == 2) {
            if (player == NULL)
                printf("Сначала создайте персонажа!\n");
            else
                player_print_card(player);
        } else if (choice == 3) {
            if (player == NULL)
                printf("Сначала создайте персонажа!\n");
            else
                handle_time_menu(player);
        } else if (choice == 4) {
            if (player == NULL)
                printf("Сначала создайте персонажа!\n");
            else
                player_put_item_manual(player);
        } else if (choice == 5) {
            if (player == NULL)
                printf("Сначала создайте персонажа!\n");
            else {
                int slot = read_int_safe("Какой слот очистить (1-5): ",
                                         1, INVENTORY_SIZE);
                player_remove_item(player, slot);
            }
        } else if (choice == 6) {
            if (player == NULL)
                printf("Сначала создайте персонажа!\n");
            else
                player_show_inventory(player);
        } else if (choice == 7) {
            if (player == NULL)
                printf("Сначала создайте персонажа!\n");
            else {
                char part[ITEM_NAME_LEN];
                read_line_safe("Что искать: ", part, sizeof(part));
                player_find_item(player, part);
            }
        } else if (choice == 8) {
            if (player == NULL)
                printf("Сначала создайте персонажа!\n");
            else
                player_write_diary(player, 0, 0);
        } else if (choice == 9) {
            if (player == NULL)
                printf("Сначала создайте персонажа!\n");
            else
                player_handle_letter(player);
        } else if (choice == 10) {
            if (player == NULL)
                printf("Сначала создайте персонажа!\n");
            else
                run_adventure(player);
        }
    }

    return 0;
}

static void menu_print(void)
{
    printf("\n=== Ферма ===\n");
    printf("0  - Выход\n");
    printf("1  - Создать / пересоздать персонажа\n");
    printf("2  - Карточка персонажа\n");
    printf("3  - Время и распорядок дня\n");
    printf("4  - Положить предмет в слот\n");
    printf("5  - Выбросить предмет\n");
    printf("6  - Инвентарь карманов\n");
    printf("7  - Поиск предмета по названию\n");
    printf("8  - Запись о состоянии в diary.txt\n");
    printf("9  - Обработать письмо от старости\n");
    printf("10 - Отправиться в приключение (подземелье)\n");
    printf("S  - Сохранить персонажа в %s\n", SAVE_FILE);
    printf("L  - Загрузить персонажа\n");
    printf("P  - Показать статистику\n");
}

static void handle_time_menu(struct Player *player)
{
    int act;

    printf("\n=== Время и распорядок дня ===\n");
    printf("Сейчас: День %d, %02d:00\n", player->day, player->hour);
    printf("1 - Лечь спать до утра\n");
    printf("2 - Ждать один час\n");

    act = read_int_safe("Выбор: ", 1, 2);

    if (act == 1) {
        player->day++;
        player->hour = MORNING_HOUR;
        player->hp += SLEEP_HEAL_VALUE;
        if (player->hp > player->max_hp)
            player->hp = player->max_hp;
        player->stamina = STAMINA_MAX;
        printf("Вы выспались! HP: %d/%d, выносливость полная.\n",
               player->hp, player->max_hp);

        /* автосохранение каждое игровое утро (вариант ЛР 7) */
        if (save_write(player, AUTOSAVE_FILE))
            printf("Утреннее автосохранение записано в %s\n",
                   AUTOSAVE_FILE);
    } else {
        player->hour++;
        if (player->hour >= DAY_HOURS) {
            player->hour = 0;
            player->day++;
        }
        printf("Вы подождали час. Сейчас: День %d, %02d:00\n",
               player->day, player->hour);
    }
}

static void commit_session_time(struct Player *player, time_t *start)
{
    long spent = (long)difftime(time(NULL), *start);

    if (player == NULL || spent <= 0)
        return;
    player->stats.total_play_sec += spent;
    *start = time(NULL);
}

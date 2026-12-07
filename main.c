#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <windows.h>
#endif

#include "player.h"
#include "map.h"

/* --- коды пунктов меню --- */
enum MenuCode {
    MENU_EXIT = 0,
    MENU_CREATE,
    MENU_CARD,
    MENU_TIME,
    MENU_PUT,
    MENU_DISCARD,
    MENU_INVERT,
    MENU_SEARCH,
    MENU_DIARY,
    MENU_LETTER,
    MENU_ADVENTURE
};

static void print_main_menu(const struct GameState *state)
{
    printf("\n=== Ферма [%s] ===\n",
           state->player == NULL ? "персонаж не создан" : state->player->name);
    printf("Время: День %d, %02d:00\n", state->day, state->hour);
    printf("─────────────────────────────\n");
    printf("0  - Выход\n");
    printf("1  - Создать / пересоздать персонажа\n");
    printf("2  - Карточка персонажа\n");
    printf("3  - Время и распорядок дня\n");
    printf("4  - Положить предмет в слот\n");
    printf("5  - Выбросить предмет\n");
    printf("6  - Инверсия карманов\n");
    printf("7  - Поиск предмета по названию\n");
    printf("8  - Записать состояние в дневник (%s)\n", DIARY_FILE);
    printf("9  - Обработать письмо от старосты\n");
    printf("10 - Отправиться в приключение (подземелье)\n");
}

/* --- пункт 1: создание / пересоздание --- */
static void menu_create_player(struct GameState *state)
{
    int confirm = 0;

    if (state->player != NULL) {
        printf("Персонаж \"%s\" уже существует!\n", state->player->name);
        confirm = read_int_safe("Точно удалить его и создать нового? (1-да, 2-нет): ", 1, 2);
        if (confirm == 2) {
            printf("Отмена. Персонаж сохранён.\n");
            return;
        }
        player_free(&state->player);
    }

    state->player = player_create();
}

/* --- пункт 2: карточка --- */
static void menu_show_card(const struct GameState *state,
                           const char item_names[][MAX_NAME_LEN])
{
    if (state->player == NULL) {
        printf("Персонаж ещё не создан! Выберите пункт 1.\n");
        return;
    }
    player_print_card(state->player, state->day, state->hour, item_names);
}

/* --- пункт 3: время и распорядок --- */
static void menu_time(struct GameState *state)
{
    int choice = -1;

    while (choice != 0) {
        printf("\n=== Время и распорядок дня ===\n");
        printf("Сейчас: День %d, %02d:00\n", state->day, state->hour);
        printf("0 - Назад в меню\n");
        printf("1 - Посмотреть на часы\n");
        printf("2 - Пропустить время (ждать)\n");
        printf("3 - Лечь спать\n");

        choice = read_int_safe("Ваш выбор: ", 0, 3);

        switch (choice) {
        case 1:
            printf("Текущее время: День %d, %02d:00\n", state->day, state->hour);
            break;

        case 2: {
            int allowed = hours_until_2am(state->hour);
            int hours = 0;

            if (allowed == 0) {
                printf("Дальше %02d:00 без сна ждать нельзя! Ложитесь спать.\n",
                       NIGHT_HOUR);
                break;
            }
            printf("До ближайших %02d:00 можно пропустить не более %d ч.\n",
                   NIGHT_HOUR, allowed);
            hours = read_int_safe("Сколько часов подождать?: ", 1, allowed);
            add_hours(&state->day, &state->hour, hours);
            printf("Прошло %d ч. Теперь: День %d, %02d:00\n",
                   hours, state->day, state->hour);
            break;
        }

        case 3:
            state->day++;
            state->hour = DAY_START_HOUR;
            printf("Вы легли спать. Утро дня %d, %02d:00\n",
                   state->day, state->hour);
            if (state->player != NULL) {
                state->player->hp = state->player->max_hp;
                state->player->stamina = state->player->max_stamina;
                printf("Здоровье и выносливость полностью восстановлены!\n");
            } else {
                printf("Персонаж не создан — восстанавливать некого.\n");
            }
            break;

        default:
            break;
        }
    }
}

/* --- пункт 4: положить предмет --- */
static void menu_put_item(struct GameState *state,
                          const char item_names[][MAX_NAME_LEN])
{
    int slot = 0, item_id = 0;

    if (state->player == NULL) {
        printf("Персонаж ещё не создан! Выберите пункт 1.\n");
        return;
    }

    slot = read_int_safe("Введи номер слота: ", 0, INVENTORY_SIZE - 1);
    item_id = read_int_safe("Введите ID предмета: ", 0, MAX_ITEMS - 1);

    state->player->inventory[slot] = item_id;
    printf("В слот %d помещён: [%s]\n", slot, item_name_by_id(item_id));
}

/* --- пункт 5: выбросить предмет --- */
static void menu_discard_item(struct GameState *state)
{
    int slot = 0, item_id = 0;

    if (state->player == NULL) {
        printf("Персонаж ещё не создан! Выберите пункт 1.\n");
        return;
    }

    slot = read_int_safe("Введи слот для удаления: ", 0, INVENTORY_SIZE - 1);
    item_id = state->player->inventory[slot];
    state->player->inventory[slot] = ITEM_EMPTY;
    printf("Вы выкинули [%s] из слота %d\n",
           item_name_by_id(item_id), slot);
}

/* --- пункт 6: инверсия --- */
static void menu_invert(struct GameState *state,
                        const char item_names[][MAX_NAME_LEN])
{
    if (state->player == NULL) {
        printf("Персонаж ещё не создан! Выберите пункт 1.\n");
        return;
    }

    printf("Инвентарь ДО инверсии:\n");
    player_print_inventory(state->player, item_names);
    player_invert_inventory(state->player);
    printf("Инвентарь ПОСЛЕ инверсии:\n");
    player_print_inventory(state->player, item_names);
}

/* --- пункт 7: поиск --- */
static void menu_search(struct GameState *state,
                        const char item_names[][MAX_NAME_LEN])
{
    char target[MAX_NAME_LEN] = {0};
    int found_id = 0;
    int i = 0;
    int found_in_inventory = 0;

    if (state->player == NULL) {
        printf("Персонаж ещё не создан! Выберите пункт 1.\n");
        return;
    }

    read_string_safe("Введите название предмета для поиска: ",
                     target, sizeof(target));

    found_id = player_find_item_id_by_name(item_names, target);
    if (found_id == -1) {
        printf("Предмет \"%s\" не найден в каталоге.\n", target);
        return;
    }

    printf("ID предмета \"%s\" равен %d.\n", target, found_id);
    for (i = 0; i < INVENTORY_SIZE; i++) {
        if (state->player->inventory[i] == found_id) {
            printf("  -> Найден в слоте %d\n", i);
            found_in_inventory = 1;
        }
    }
    if (!found_in_inventory)
        printf("  -> Предмет есть в каталоге, но нет в инвентаре.\n");
}

/* --- пункт 8: дневник --- */
static void menu_diary(struct GameState *state,
                       const char item_names[][MAX_NAME_LEN])
{
    if (state->player == NULL) {
        printf("Персонаж ещё не создан! Выберите пункт 1.\n");
        return;
    }

    player_write_diary(state->player, state->day, state->hour, item_names);
    printf("Дневник успешно сохранён в %s\n", DIARY_FILE);
}

/* --- пункт 9: письмо --- */
static void menu_letter(struct GameState *state,
                        const char item_names[][MAX_NAME_LEN])
{
    int id0 = 0;

    if (state->player == NULL) {
        printf("Персонаж ещё не создан! Выберите пункт 1.\n");
        return;
    }

    id0 = state->player->inventory[0];
    process_npc_dialogue(state->player->name, state->day,
                         item_name_by_id(id0));
}

int main(void)
{
#ifdef _WIN32
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
#endif

    struct GameState state = { 1, DAY_START_HOUR, NULL };
    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    int choice = -1;

    srand((unsigned)time(NULL));

    load_item_names(item_names);

    do {
        print_main_menu(&state);
        choice = read_int_safe("Введи № действия (0-10): ", 0, 10);

        switch ((enum MenuCode)choice) {
        case MENU_CREATE:   menu_create_player(&state); break;
        case MENU_CARD:     menu_show_card(&state, item_names); break;
        case MENU_TIME:     menu_time(&state); break;
        case MENU_PUT:      menu_put_item(&state, item_names); break;
        case MENU_DISCARD:  menu_discard_item(&state); break;
        case MENU_INVERT:   menu_invert(&state, item_names); break;
        case MENU_SEARCH:   menu_search(&state, item_names); break;
        case MENU_DIARY:    menu_diary(&state, item_names); break;
        case MENU_LETTER:   menu_letter(&state, item_names); break;
        case MENU_ADVENTURE: run_adventure(&state); break;
        case MENU_EXIT:
            if (state.player != NULL) {
                printf("До встречи, %s!\n", state.player->name);
                player_free(&state.player);
            } else {
                printf("До встречи!\n");
            }
            break;
        default:
            printf("Неверная команда.\n");
            break;
        }
    } while (choice != MENU_EXIT);

    return 0;
}

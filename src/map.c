#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "map.h"
#include "utils.h"
#include "save.h"

/* ==================== генерация и память ==================== */

int map_generate_floor(struct Map **map, struct Player *player, int depth)
{
    struct Map *m = malloc(sizeof(struct Map));
    int x, y, tries;

    if (m == NULL)
        return 0;

    m->width = MAP_WIDTH;
    m->height = MAP_HEIGHT;
    m->entity_count = 0;
    m->entities = NULL;
    m->floors_passed = depth - 1;

    m->cells = malloc(m->height * sizeof(char *));
    if (m->cells == NULL) {
        free(m);
        return 0;
    }
    for (y = 0; y < m->height; y++) {
        m->cells[y] = malloc(m->width * sizeof(char));
        if (m->cells[y] == NULL) {
            map_free(&m);
            return 0;
        }
        for (x = 0; x < m->width; x++) {
            if (x == 0 || x == m->width - 1 ||
                y == 0 || y == m->height - 1)
                m->cells[y][x] = CELL_WALL;
            else
                m->cells[y][x] = CELL_EMPTY;
        }
    }

    /* герой всегда входит в левый верхний угол */
    player->x = 1;
    player->y = 1;

    /* ищем место для лестницы вверх U */
    m->up_x = 1;
    m->up_y = 1;
    for (tries = 0; tries < 1000; tries++) {
        x = 1 + rand() % (m->width - 2);
        y = 1 + rand() % (m->height - 2);
        if (x == 1 && y == 1)
            continue;
        m->up_x = x;
        m->up_y = y;
        break;
    }
    m->cells[m->up_y][m->up_x] = CELL_STAIR_UP;

    /* ищем место для лестницы вниз D */
    for (tries = 0; tries < 1000; tries++) {
        x = 1 + rand() % (m->width - 2);
        y = 1 + rand() % (m->height - 2);
        if (x == 1 && y == 1)
            continue;
        if (x == m->up_x && y == m->up_y)
            continue;
        m->cells[y][x] = CELL_STAIR_DOWN;
        break;
    }

    if (!entities_spawn(m, player->x, player->y, depth)) {
        map_free(&m);
        return 0;
    }

    *map = m;
    return 1;
}

int spawn_new_floor(struct Map **map, struct Player *player, int depth)
{
    /* старый этаж освобождается со своими сообщениями */
    if (*map != NULL)
        map_free(map);
    return map_generate_floor(map, player, depth);
}

void map_free(struct Map **map)
{
    int y;

    if (map == NULL || *map == NULL)
        return;

    if ((*map)->entities != NULL) {
        printf("Память массива сущностей по адресу %p освобождена\n",
               (void *)(*map)->entities);
        free((*map)->entities);
    }
    for (y = 0; y < (*map)->height; y++)
        free((*map)->cells[y]);
    free((*map)->cells);
    printf("Память структуры по адресу %p освобождена\n", (void *)*map);
    free(*map);
    *map = NULL;
}

/* ==================== отрисовка ==================== */

static int is_walkable(char cell)
{
    return (cell == CELL_EMPTY ||
            cell == CELL_STAIR_DOWN ||
            cell == CELL_STAIR_UP);
}

void map_render(const struct Map *map, const struct Player *player)
{
    int x, y;

    printf("\nЭтаж (глубина %d)\n", map->floors_passed + 1);
    for (y = 0; y < map->height; y++) {
        for (x = 0; x < map->width; x++) {
            int idx = entities_find_at(map->entities, map->entity_count,
                                       x, y);

            if (x == player->x && y == player->y)
                printf("@");
            else if (idx != -1)
                printf("%s", entity_symbol(map->entities[idx].type));
            else
                printf("%c", map->cells[y][x]);
        }
        printf("\n");
    }
    printf("Легенда: @ - герой, r - обломки, b - завал, M - монстр,\n");
    printf("         + - куст, F - фонтан, C - кристалл, D - вниз, U - вверх\n");
}

/* ==================== игровой цикл похода ==================== */

static void advance_hour(struct Player *p, int hours)
{
    p->hour += hours;
    while (p->hour >= DAY_HOURS) {
        p->hour -= DAY_HOURS;
        p->day++;
    }
}

void run_adventure(struct Player *p)
{
    struct Map *map = NULL;
    char cmd;
    char event[128];
    int left_safely = 0;
    int floor_depth = 1;
    int hero_dead = 0;
    int res_gathered = 0;
    int monsters_killed = 0;
    time_t floor_start;

    if (!map_generate_floor(&map, p, floor_depth)) {
        printf("Ошибка: не удалось сгенерировать этаж!\n");
        return;
    }
    floor_start = time(NULL);

    if (floor_depth > p->stats.max_floor)
        p->stats.max_floor = floor_depth;

    printf("\n=== ПРИКЛЮЧЕНИЕ: глубина %d ===\n", floor_depth);
    printf("Реликвия: %s\n",
           p->relic.effect == RELIC_NONE ? "нет" : p->relic.name);
    printf("Найдите лестницу D и спускайтесь глубже,\n");
    printf("или встаньте на U и нажмите Q, чтобы уйти домой.\n");

    while (!left_safely) {
        int dx = 0, dy = 0;

        strcpy(event, "");
        map_render(map, p);
        cmd = read_char_safe("Команда (W/A/S/D/Q): ");

        if (cmd == 'q') {
            if (p->x == map->up_x && p->y == map->up_y) {
                printf("Вы поднимаетесь по лестнице U и возвращаетесь домой!\n");
                printf("Заработанное золото осталось при вас: %d\n", p->gold);
                left_safely = 1;
            } else {
                printf("Домой можно уйти, только стоя на лестнице вверх (U)!\n");
            }
            continue;
        }

        if (cmd == 'w')      { dx = 0; dy = -1; }
        else if (cmd == 's') { dx = 0; dy = 1; }
        else if (cmd == 'a') { dx = -1; dy = 0; }
        else if (cmd == 'd') { dx = 1; dy = 0; }
        else {
            printf("Неизвестная команда! Используйте W/A/S/D/Q.\n");
            continue;
        }

        {
            int nx = p->x + dx;
            int ny = p->y + dy;
            char cell;
            int idx, should_move;

            if (nx < 0 || nx >= map->width || ny < 0 || ny >= map->height) {
                printf("Стена! Так нельзя.\n");
                continue;
            }
            cell = map->cells[ny][nx];
            if (!is_walkable(cell)) {
                printf("Стена! Так нельзя.\n");
                continue;
            }

            if (cell == CELL_STAIR_DOWN) {
                p->stamina -= relic_floor_cost(&p->relic);
                if (p->stamina <= 0) {
                    printf("\nСил не хватило даже на спуск! Вы теряете сознание...\n");
                    p->gold /= 2;
                    printf("Потеряна половина золота: осталось %d\n", p->gold);
                    left_safely = 1;
                    continue;
                }
                map->floors_passed++;
                floor_depth = map->floors_passed + 1;
                printf("\nВы спускаетесь по лестнице D... Глубина: %d\n",
                       floor_depth);

                stats_update_floor_time(p,
                    (int)difftime(time(NULL), floor_start));

                p->gold += BASE_GOLD_REWARD * map->floors_passed
                         * relic_gold_multiplier(&p->relic);
                printf("Награда за этаж: +%d золота (всего: %d)\n",
                       BASE_GOLD_REWARD * map->floors_passed
                       * relic_gold_multiplier(&p->relic), p->gold);

                player_reset_floor_buffs(p);
                advance_hour(p, 1);
                if (floor_depth > p->stats.max_floor)
                    p->stats.max_floor = floor_depth;

                if (!spawn_new_floor(&map, p, floor_depth)) {
                    printf("Ошибка: новый этаж не сгенерировался!\n");
                    left_safely = 1;
                    continue;
                }
                floor_start = time(NULL);

                if (rand() % 100 < RELIC_FIND_CHANCE_PCT)
                    relic_offer_choice(p);
                continue;
            }

            idx = entities_find_at(map->entities, map->entity_count, nx, ny);
            if (idx != -1 && map->entities[idx].is_alive) {
                p->stamina -= INTERACT_STAMINA_COST;
                should_move = entity_interact(&map->entities[idx], p,
                                              floor_depth, &hero_dead,
                                              event, sizeof(event));
                if ((map->entities[idx].type == ENT_RUBBLE ||
                     map->entities[idx].type == ENT_BLOCKAGE) &&
                    !map->entities[idx].is_alive)
                    res_gathered++;
                if (map->entities[idx].type == ENT_MONSTER &&
                    !map->entities[idx].is_alive)
                    monsters_killed++;

                if (should_move) {
                    p->x = nx;
                    p->y = ny;
                    stats_add_step(p);
                    p->stamina -= relic_step_cost(&p->relic);
                    relic_troll_heal(&p->relic, p);
                }
            } else {
                p->x = nx;
                p->y = ny;
                stats_add_step(p);
                p->stamina -= relic_step_cost(&p->relic);
                relic_troll_heal(&p->relic, p);
                strcpy(event, "Вы сделали шаг.");
            }
        }

        printf("\nДействие: %s\n", event);
        printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | День %d, %02d:00\n",
               p->hp, p->max_hp, p->stamina, STAMINA_MAX,
               p->gold, p->day, p->hour);

        if (hero_dead) {
            printf("\nГерой пал в бою! Вы теряете сознание...\n");
            p->gold /= 2;
            printf("Потеряна половина золота: осталось %d\n", p->gold);
            left_safely = 1;
        } else if (p->stamina <= 0) {
            printf("\nВыносливость кончилась! Вы теряете сознание от усталости...\n");
            p->gold /= 2;
            printf("Потеряна половина золота: осталось %d\n", p->gold);
            left_safely = 1;
        }
    }

    /* возвращение на ферму */
    advance_hour(p, 2);
    map_free(&map);

    printf("\n=== Возвращение на ферму ===\n");
    printf("Собрано ресурсов: %d, побеждено монстров: %d\n",
           res_gathered, monsters_killed);
    player_write_diary(p, res_gathered, monsters_killed);

    /* автосохранение после возвращения из похода (вариант ЛР 7) */
    if (save_write(p, AUTOSAVE_FILE))
        printf("Автосохранение записано в %s\n", AUTOSAVE_FILE);
}

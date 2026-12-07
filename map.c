#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "map.h"
#include "utils.h"

/* ==================== память ==================== */

struct Map *map_create(int height, int width)
{
    struct Map *m = (struct Map *)malloc(sizeof(struct Map));
    int i = 0;

    if (m == NULL) {
        printf("Ошибка: не удалось выделить память под карту!\n");
        return NULL;
    }

    m->width = width;
    m->height = height;
    m->floors_passed = 0;
    m->up_x = 0;   m->up_y = 0;
    m->down_x = 0; m->down_y = 0;
    m->vis_radius = 0;
    m->entities = NULL;
    m->entity_count = 0;

    m->cells = (char **)malloc((size_t)height * sizeof(char *));
    if (m->cells == NULL) {
        printf("Ошибка: не удалось выделить память под строки карты!\n");
        free(m);
        return NULL;
    }

    for (i = 0; i < height; i++) {
        m->cells[i] = (char *)calloc((size_t)width, sizeof(char));
        if (m->cells[i] == NULL) {
            while (--i >= 0)
                free(m->cells[i]);
            free(m->cells);
            free(m);
            printf("Ошибка: не удалось выделить память под строку карты!\n");
            return NULL;
        }
    }
    return m;
}

void map_free(struct Map **map)
{
    struct Map *m = NULL;
    int i = 0;

    if (map == NULL || *map == NULL)
        return;

    m = *map;
    entities_free(&m->entities, &m->entity_count); /* сначала сущности */

    if (m->cells != NULL) {
        for (i = 0; i < m->height; i++)
            free(m->cells[i]);
        free(m->cells);
    }
    printf("Память структуры по адресу %p освобождена\n", (void *)m);
    free(m);
    *map = NULL;
}

/* ==================== генерация ==================== */

/* Рамка стен + пустой пол. Препятствия теперь — живые сущности. */
static void map_fill(struct Map *m)
{
    int x = 0, y = 0;

    for (y = 0; y < m->height; y++) {
        for (x = 0; x < m->width; x++) {
            if (y == 0 || y == m->height - 1 || x == 0 || x == m->width - 1)
                m->cells[y][x] = CELL_WALL;
            else
                m->cells[y][x] = CELL_EMPTY;
        }
    }
}

static int find_free_cell(const struct Map *m, int *x, int *y)
{
    int attempts = 0;
    int cx = 0, cy = 0;

    for (attempts = 0; attempts < m->width * m->height * 10; attempts++) {
        cx = rand() % m->width;
        cy = rand() % m->height;
        if (m->cells[cy][cx] == CELL_EMPTY) {
            *x = cx;
            *y = cy;
            return 1;
        }
    }

    for (cy = 0; cy < m->height; cy++)
        for (cx = 0; cx < m->width; cx++)
            if (m->cells[cy][cx] == CELL_EMPTY) {
                *x = cx;
                *y = cy;
                return 1;
            }
    return 0;
}

static int place_stair_up(struct Map *m, int near_x, int near_y, int *ux, int *uy)
{
    int dx = 0, dy = 0, r = 0;

    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            int nx = near_x + dx;
            int ny = near_y + dy;
            if (dx == 0 && dy == 0)
                continue;
            if (nx < 0 || nx >= m->width || ny < 0 || ny >= m->height)
                continue;
            if (m->cells[ny][nx] == CELL_EMPTY) {
                m->cells[ny][nx] = CELL_STAIR_UP;
                *ux = nx;
                *uy = ny;
                return 1;
            }
        }
    }

    for (r = 2; r < m->width + m->height; r++) {
        for (dy = -r; dy <= r; dy++) {
            for (dx = -r; dx <= r; dx++) {
                int nx = near_x + dx;
                int ny = near_y + dy;
                if (nx < 0 || nx >= m->width || ny < 0 || ny >= m->height)
                    continue;
                if (nx == near_x && ny == near_y)
                    continue;
                if (m->cells[ny][nx] == CELL_EMPTY) {
                    m->cells[ny][nx] = CELL_STAIR_UP;
                    *ux = nx;
                    *uy = ny;
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int is_walkable(char cell)
{
    return (cell == CELL_EMPTY ||
            cell == CELL_STAIR_DOWN ||
            cell == CELL_STAIR_UP);
}

int map_generate_floor(struct Map *map, struct Player *player)
{
    int hx = 0, hy = 0, ux = 0, uy = 0, dx = 0, dy = 0;

    if (!find_free_cell(map, &hx, &hy))
        return 0;
    if (!place_stair_up(map, hx, hy, &ux, &uy))
        return 0;
    if (!find_free_cell(map, &dx, &dy))
        return 0;

    map->cells[dy][dx] = CELL_STAIR_DOWN;
    map->up_x = ux;
    map->up_y = uy;
    map->down_x = dx;
    map->down_y = dy;

    player->x = hx;
    player->y = hy;
    return 1;
}

/* ==================== отрисовка ==================== */

void map_render(const struct Map *map, int hero_x, int hero_y)
{
    int y = 0, x = 0;

    for (y = 0; y < map->height; y++) {
        for (x = 0; x < map->width; x++) {
            int dist_x = x - hero_x;
            int dist_y = y - hero_y;
            int idx = 0;

            if (dist_x < 0) dist_x = -dist_x;
            if (dist_y < 0) dist_y = -dist_y;

            if (dist_x > map->vis_radius || dist_y > map->vis_radius) {
                putchar(CELL_UNKNOWN);
                continue;
            }
            if (x == hero_x && y == hero_y) {
                putchar(CELL_HERO);
                continue;
            }
            /* живая сущность рисуется поверх клетки */
            idx = entity_find_at(map, x, y);
            if (idx != -1) {
                putchar(map->entities[idx].symbol);
                continue;
            }
            putchar(map->cells[y][x]);
        }
        putchar('\n');
    }
}

/* ==================== ввод ==================== */

static enum Direction read_direction(void)
{
    char buffer[MAX_LINE_LEN];
    size_t i = 0;

    for (;;) {
        printf("Куда идём? (W/A/S/D — движение, Q — домой): ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
            return DIR_QUIT;

        for (i = 0; buffer[i] != '\0'; i++) {
            char c = (char)tolower((unsigned char)buffer[i]);
            if (c == CMD_UP)    return DIR_UP;
            if (c == CMD_DOWN)  return DIR_DOWN;
            if (c == CMD_LEFT)  return DIR_LEFT;
            if (c == CMD_RIGHT) return DIR_RIGHT;
            if (c == CMD_HOME)  return DIR_QUIT;
            if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
                break;
        }
        printf("Такого направления нет! Доступны W, A, S, D, Q.\n");
    }
}

/* ==================== вылазка ==================== */

static void spawn_new_floor(struct Map **map, struct Player *player)
{
    int height = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    int width  = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);

    map_free(map);
    *map = map_create(height, width);
    if (*map == NULL)
        return;

    map_fill(*map);
    if (!map_generate_floor(*map, player)) {
        printf("Новый этаж оказался непригодным для жизни. Эвакуация!\n");
        map_free(map);
        return;
    }
    (*map)->vis_radius = VIS_MIN_RADIUS
                       + rand() % (VIS_MAX_RADIUS - VIS_MIN_RADIUS + 1);
    entities_spawn(*map, player->x, player->y);
    player_reset_floor_buffs(player); /* эффекты фонтана не переживают этаж */
}

static void print_hud(const struct GameState *state, const struct Map *map)
{
    const struct Player *p = state->player;

    printf("\nHP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
           p->hp, p->max_hp,
           p->stamina, p->max_stamina,
           p->gold,
           map->floors_passed + 1,
           state->hour);
}

/* Обморок: домой, утро следующего дня, восстановление */
static int go_faint(struct GameState *state)
{
    struct Player *p = state->player;

    printf("\n!!! Герой падает без сил! Спасательная служба доставляет его домой. !!!\n");
    p->gold /= FAINT_GOLD_DIVISOR;
    printf("За услуги забрана половина золота. Осталось: %d\n", p->gold);

    state->day++;
    state->hour = DAY_START_HOUR;
    p->hp = p->max_hp;
    p->stamina = p->max_stamina;
    printf("Вы очнулись дома утром дня %d, %02d:00. Силы восстановлены.\n",
           state->day, state->hour);
    return 1;
}

void run_adventure(struct GameState *state)
{
    struct Player *p = state->player;
    struct Map *map = NULL;
    enum Direction dir = DIR_NONE;
    int faint = 0;
    int left_safely = 0;
    int resources_mined = 0;
    int monsters_defeated = 0;
    int floor_depth = 1;

    /* --- допуск к походу --- */
    if (p == NULL) {
        printf("Сначала создайте персонажа (пункт 1)!\n");
        return;
    }
    if (p->stamina <= 0) {
        printf("Выносливость на нуле — сначала отдохните (пункт 3).\n");
        return;
    }
    if (state->hour == NIGHT_HOUR) {
        printf("Уже %02d:00 ночи! Отправляться в приключение нельзя.\n", NIGHT_HOUR);
        return;
    }

    /* --- первый этаж --- */
    {
        int height = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
        int width  = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);

        map = map_create(height, width);
        if (map == NULL)
            return;

        map_fill(map);
        if (!map_generate_floor(map, p)) {
            printf("Не удалось разместить героя и лестницы — этаж слишком тесен.\n");
            map_free(&map);
            return;
        }
        map->vis_radius = VIS_MIN_RADIUS
                        + rand() % (VIS_MAX_RADIUS - VIS_MIN_RADIUS + 1);
        if (!entities_spawn(map, p->x, p->y))
            printf("Этаж пуст — ни одного объекта не появилось.\n");
        player_reset_floor_buffs(p);
    }

    printf("\nВы спускаетесь в подземелье! Радиус видимости: %d\n", map->vis_radius);
    printf("Легенда: # — стена, R — обломки, B — завал, + — целебный куст,\n");
    printf("         M — монстр, F — фонтан, * — кристалл крови,\n");
    printf("         D — вниз, U — наверх, @ — вы, ? — туман.\n");
    printf("R и B разбираются (2 выносливости за удар): из обломков падает Дерево,\n");
    printf("из завала — Камень. На M — бой.\n");
    printf("Реликвия: %s\n",
           p->relic.effect == RELIC_NONE ? "нет" : p->relic.name);

    /* --- игровой цикл: Input -> Update -> Render --- */
    do {
        char event[EVENT_MSG_LEN] = "";

        /* ---------- INPUT ---------- */
        dir = read_direction();

        if (dir == DIR_QUIT) {
            if (p->x == map->up_x && p->y == map->up_y) {
                printf("Вы поднимаетесь по лестнице U и возвращаетесь домой!\n");
                printf("Заработанное золото осталось при вас: %d\n", p->gold);
                left_safely = 1;
            } else {
                printf("Домой можно уйти, только стоя на лестнице вверх (U)!\n");
            }
            continue;
        }

        /* ---------- UPDATE ---------- */
        {
            int nx = p->x, ny = p->y;
            int idx = 0;

            switch (dir) {
            case DIR_UP:    ny = p->y - 1; nx = p->x;     break;
            case DIR_DOWN:  ny = p->y + 1; nx = p->x;     break;
            case DIR_LEFT:  nx = p->x - 1; ny = p->y;     break;
            case DIR_RIGHT: nx = p->x + 1; ny = p->y;     break;
            default: continue;
            }

            if (nx < 0 || nx >= map->width || ny < 0 || ny >= map->height) {
                snprintf(event, sizeof(event),
                         "Впереди стена подземелья! Дальше пути нет.");
            } else {
                idx = entity_find_at(map, nx, ny);

                if (idx != -1) {
                    struct Entity *ent = &map->entities[idx];
                    int should_move = 0;

                    /* активное действие на месте: рубка или бой */
                    p->stamina -= ACTION_STAMINA_COST;

                    should_move = entity_interact(map, ent, p,
                                                  event, sizeof(event));

                    if (!ent->is_alive) {
                        if (ent->type == ENT_RUBBLE || ent->type == ENT_BLOCKAGE)
                            resources_mined++;
                        if (ent->type == ENT_MONSTER)
                            monsters_defeated++;
                    }

                    if (should_move) {
                        p->x = nx;
                        p->y = ny;
                        p->stamina -= relic_step_cost(&p->relic);
                        relic_troll_heal(&p->relic, p);
                    }
                } else {
                    /* пустая клетка или лестница — обычный шаг */
                    p->x = nx;
                    p->y = ny;
                    p->stamina -= relic_step_cost(&p->relic);
                    relic_troll_heal(&p->relic, p);
                    snprintf(event, sizeof(event), "Вы сделали шаг.");

                    if (map->cells[ny][nx] == CELL_STAIR_DOWN) {
                        int gold_gain = 0;

                        map->floors_passed++;
                        floor_depth = map->floors_passed + 1;
                        printf("\nВы спускаетесь по лестнице D... Глубина: %d\n",
                               floor_depth);

                        p->stamina -= relic_floor_cost(&p->relic);
                        if (p->stamina <= 0) {
                            p->stamina = 0;
                            faint = go_faint(state);
                        }

                        if (!faint) {
                            add_hours(&state->day, &state->hour, FLOOR_TIME_COST);
                            if (state->hour == NIGHT_HOUR) {
                                printf("Стрелки часов дошли до %02d:00 ночи...\n",
                                       NIGHT_HOUR);
                                faint = go_faint(state);
                            }
                        }

                        if (!faint) {
                            gold_gain = BASE_GOLD_REWARD * map->floors_passed
                                      * relic_gold_multiplier(&p->relic);
                            p->gold += gold_gain;
                            printf("Награда за этаж: +%d золота (всего: %d)\n",
                                   gold_gain, p->gold);

                            spawn_new_floor(&map, p);
                            if (map == NULL)
                                return;

                            if (rand() % 100 < RELIC_FIND_CHANCE_PCT)
                                relic_offer_choice(p);
                        }
                    }
                }
            }

            /* проверки состояния героя после хода */
            if (!faint && p->hp <= 0) {
                p->hp = 0;
                faint = go_faint(state);
            }
            if (!faint && p->stamina <= 0) {
                p->stamina = 0;
                faint = go_faint(state);
            }
        }

        /* ---------- RENDER ---------- */
        if (!faint && !left_safely) {
            print_hud(state, map);
            map_render(map, p->x, p->y);
            printf("Событие: %s\n", event);
        }

    } while (!faint && !left_safely);

    /* --- дозапись отчёта в дневник --- */
    adventure_log_to_diary(p, state->day, floor_depth,
                           resources_mined, monsters_defeated);
    printf("Отчёт о вылазке записан в %s (ресурсов: %d, монстров: %d)\n",
           DIARY_FILE, resources_mined, monsters_defeated);

    map_free(&map);
}

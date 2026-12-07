#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "utils.h"

const char *item_name_by_id(int id)
{
    switch (id) {
    case ITEM_WOOD:   return "Дерево";
    case ITEM_STONE:  return "Камень";
    case ITEM_SEEDS:  return "Семена";
    case ITEM_IRON:   return "Железо";
    case ITEM_COAL:   return "Уголь";
    case ITEM_AXE:    return "Топор";
    case ITEM_APPLE:  return "Яблоко";
    case ITEM_PICKAXE:return "Кирка";
    case ITEM_WHEAT:  return "Пшеница";
    default:          return "Пусто";
    }
}

void load_item_names(char item_names[][MAX_NAME_LEN])
{
    FILE *file = fopen(ITEM_NAME_FILE, "r");
    int i = 0;
    int count = 0;
    char line[MAX_LINE_LEN];

    if (file == NULL) {
        /* файла нет — используем каталог по умолчанию */
        for (i = 0; i < MAX_ITEMS; i++) {
            strncpy(item_names[i], item_name_by_id(i), MAX_NAME_LEN - 1);
            item_names[i][MAX_NAME_LEN - 1] = '\0';
        }
        return;
    }

    while (count < MAX_ITEMS && fgets(line, sizeof(line), file) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n')
            line[len - 1] = '\0';
        strncpy(item_names[count], line, MAX_NAME_LEN - 1);
        item_names[count][MAX_NAME_LEN - 1] = '\0';
        count++;
    }
    fclose(file);

    for (i = count; i < MAX_ITEMS; i++) {
        strncpy(item_names[i], item_name_by_id(i), MAX_NAME_LEN - 1);
        item_names[i][MAX_NAME_LEN - 1] = '\0';
    }
}

int read_int_safe(const char *prompt, int min_val, int max_val)
{
    char buffer[MAX_LINE_LEN];
    char *endptr = NULL;
    long val = 0;

    for (;;) {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            clearerr(stdin);
            printf("Ввод прерван, использую минимум (%d).\n", min_val);
            return min_val;
        }

        val = strtol(buffer, &endptr, 10);

        if (endptr == buffer || (*endptr != '\n' && *endptr != '\0')) {
            printf("Некорректный ввод. Введите целое число.\n");
            continue;
        }
        if (val < INT_MIN || val > INT_MAX) {
            printf("Число слишком большое.\n");
            continue;
        }
        if (val < min_val || val > max_val) {
            printf("Число должно быть от %d до %d.\n", min_val, max_val);
            continue;
        }
        return (int)val;
    }
}

void read_string_safe(const char *prompt, char *buf, size_t buf_size)
{
    if (prompt != NULL)
        printf("%s", prompt);

    if (fgets(buf, (int)buf_size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }

    {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n')
            buf[len - 1] = '\0';
    }
}

void add_hours(int *day, int *hour, int hours)
{
    *hour += hours;
    while (*hour >= HOURS_PER_DAY) {
        (*day)++;
        *hour -= HOURS_PER_DAY;
    }
}

int hours_until_2am(int hour)
{
    if (hour == NIGHT_HOUR)
        return 0;              /* граница ночи достигнута */
    if (hour < NIGHT_HOUR)
        return NIGHT_HOUR - hour;
    return HOURS_PER_DAY + NIGHT_HOUR - hour; /* до 02:00 следующих суток */
}

int replace_tag_in_line(char *line, const char *tag, const char *replacement)
{
    int count = 0;
    char *pos = line;
    size_t tag_len = strlen(tag);
    size_t replace_len = strlen(replacement);

    if (tag_len == 0)
        return 0;

    while ((pos = strstr(pos, tag)) != NULL) {
        size_t remaining = strlen(pos);
        memmove(pos + replace_len, pos + tag_len, remaining - tag_len + 1);
        memcpy(pos, replacement, replace_len);
        pos += replace_len;
        count++;
    }
    return count;
}

void process_npc_dialogue(const char *hero_name, int day, const char *item0_name)
{
    FILE *in = fopen(NPC_INPUT_FILE, "r");
    FILE *out = fopen(NPC_OUTPUT_FILE, "w");
    char line[MAX_LINE_LEN];
    char day_str[16];

    if (in == NULL) {
        printf("Ошибка: не удалось открыть %s\n", NPC_INPUT_FILE);
        return;
    }
    if (out == NULL) {
        printf("Ошибка: не удалось создать %s\n", NPC_OUTPUT_FILE);
        fclose(in);
        return;
    }

    sprintf(day_str, "%d", day);

    printf("\n=== Обработка письма от старосты ===\n");
    while (fgets(line, sizeof(line), in) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n')
            line[len - 1] = '\0';

        replace_tag_in_line(line, "<NAME>", hero_name);
        replace_tag_in_line(line, "<DAY>", day_str);
        replace_tag_in_line(line, "<ITEM>", item0_name);

        printf("%s\n", line);
        fprintf(out, "%s\n", line);
    }

    fclose(in);
    fclose(out);
    printf("=== Готово. Результат сохранён в %s ===\n", NPC_OUTPUT_FILE);
}

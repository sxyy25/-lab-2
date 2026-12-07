#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

/* --- размеры строк и массивов --- */
#define MAX_NAME_LEN     64
#define MAX_LINE_LEN     128
#define MAX_FARMER_NAME  32
#define MAX_ITEMS        10
#define INVENTORY_SIZE   10

/* --- файлы проекта --- */
#define ITEM_NAME_FILE   "items.txt"
#define DIARY_FILE       "diary.txt"
#define NPC_INPUT_FILE   "input.txt"
#define NPC_OUTPUT_FILE  "output.txt"

/* --- время --- */
#define HOURS_PER_DAY    24
#define DAY_START_HOUR   8    /* утро после сна */
#define NIGHT_HOUR       2    /* 02:00 — граница ночи */

/* --- коды предметов --- */
enum ItemCode {
    ITEM_EMPTY = 0,
    ITEM_WOOD,
    ITEM_STONE,
    ITEM_SEEDS,
    ITEM_IRON,
    ITEM_COAL,
    ITEM_AXE,
    ITEM_APPLE,
    ITEM_PICKAXE,
    ITEM_WHEAT
};

/* --- каталог предметов --- */
const char *item_name_by_id(int id);
void load_item_names(char item_names[][MAX_NAME_LEN]);

/* --- защищённый ввод --- */
int  read_int_safe(const char *prompt, int min_val, int max_val);
void read_string_safe(const char *prompt, char *buf, size_t buf_size);

/* --- время --- */
void add_hours(int *day, int *hour, int hours);
int  hours_until_2am(int hour);

/* --- письмо старосты (шаблонизатор) --- */
int  replace_tag_in_line(char *line, const char *tag, const char *replacement);
void process_npc_dialogue(const char *hero_name, int day, const char *item0_name);

#endif /* UTILS_H */

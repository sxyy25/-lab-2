#ifndef SAVE_H
#define SAVE_H

#include <time.h>

#include "player.h"

#define SAVE_FILE     "save.txt"
#define BACKUP_FILE   "save.bak"
#define AUTOSAVE_FILE "autosave.txt"

int  save_write(const struct Player *player, const char *filename);
int  save_load(const char *filename, struct Player **player);
void save_backup(void);
int  save_restore_backup(void);
void stats_commit_session(struct Player *player, time_t *session_start);

#endif

#ifndef UTILS_H
#define UTILS_H

void clear_input(void);
int  read_int_safe(const char *prompt, int min, int max);
void read_line_safe(const char *prompt, char *buffer, int size);
char read_char_safe(const char *prompt);
int  ask_yes_no(const char *prompt);

#endif

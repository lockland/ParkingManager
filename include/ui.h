#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include <stddef.h>

void ui_clear(void);
void ui_pause(void);
void ui_title(const char* title);
void ui_message(const char* message);

int ui_read_int(const char* prompt, int min, int max);
float ui_read_float(const char* prompt, float min);
void ui_read_string(const char* prompt, char* buffer, size_t size);

/* Read one key without waiting for Enter (cross-platform). Returns EOF on error. */
int ui_getch(void);

/* Read a password from terminal without echoing characters; prints '*' per char. */
void ui_read_password(const char* prompt, char* buffer, size_t size);

/* Move cursor to column x and row y (0-based). */
void ui_gotoxy(int x, int y);

/* Set terminal color. fg and bg are -1 for default or 0-7 for standard colors. */
void ui_set_color(int fg, int bg);

/* Reset terminal colors to defaults. */
void ui_reset_color(void);

/* Legacy compatibility: names used by original code */
void gotoxy(int x, int y);
void setColor(const char* code);

#endif

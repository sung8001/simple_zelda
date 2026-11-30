#ifndef UI_H
#define UI_H

#include "game.h"

int get_str_width(const char *str);
int center_x(const char *text);
int center_y(int lines);
void init_ui(void);
void clear_screen(void);
int show_title(void);
void show_help(void);
void input_name(char *out, size_t max_len);
int ask_yes_no(const char *speaker, const char *msg);
void draw_map(const Player *p);
int show_pause_menu(void);
void show_status(const Player *p);
void print_dialog(const char *speaker, const char *msg);
void close_ui(void);

#endif
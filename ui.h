/* ui.h - меню, сетка попыток, клавиатура, ввод и игровой раунд (Человек B) */
#ifndef UI_H
#define UI_H

#include <stddef.h>
#include "types.h"

#define UI_MENU_INVALID  (-1)
#define UI_MENU_EOF      (-2)

#define UI_GUESS_OK     0
#define UI_GUESS_QUIT   1
#define UI_GUESS_EOF   (-1)

#define GAME_FINISHED   0    /* раунд сыгран, статистика обновлена           */
#define GAME_ABORTED    1    /* игрок прервал раунд (статистика не меняется) */
#define GAME_EOF       (-1)  /* ввод закончился (Ctrl+D / Ctrl+Z)            */

void ui_init(void);                 /* UTF-8 и ANSI-цвета (важно для Windows) */
void ui_toggle_color(void);

int  ui_menu(void);                 /* 0..4, либо UI_MENU_INVALID / UI_MENU_EOF */
int  ui_read_line(const char *prompt, char *buf, size_t n);   /* 0 - ок, -1 - EOF */

/* Просит слово, пока не будет корректным и из словаря. */
int  ui_read_guess(const Dictionary *d, Word *out);

void ui_draw_board(const Attempt *tries, int n);
void ui_draw_keyboard(const LetterState keys[ALPHABET_SIZE]);
void ui_show_result(int won, const Word *secret, int tries_used);
void ui_show_stats(const Stats *s);
void ui_show_rules(void);

/* Один раунд игры: загадывает слово, ведёт попытки, обновляет статистику. */
int  game_play_round(const Dictionary *d, Stats *stats);

#endif

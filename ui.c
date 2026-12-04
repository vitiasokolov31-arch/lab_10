/* ui.c - интерфейс и игровой раунд (Человек B) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui.h"
#include "dict.h"
#include "check.h"
#include "stats.h"

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

#define C_RESET   "\x1b[0m"
#define C_GREEN   "\x1b[42;30m"
#define C_YELLOW  "\x1b[43;30m"
#define C_GRAY    "\x1b[100;97m"

#define BOX_W 34

static int use_color = 1;

/* ---------- служебное ---------- */

void ui_init(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(h, &mode))
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
}

void ui_toggle_color(void)
{
    use_color = !use_color;
}

static int utf8_len(const char *s)
{
    int n = 0;
    for (; *s; s++)
        if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}

static void box_rule(const char *l, const char *fill, const char *r)
{
    printf("%s", l);
    for (int i = 0; i < BOX_W; i++) printf("%s", fill);
    printf("%s\n", r);
}

static void box_line(const char *text)
{
    int pad = BOX_W - utf8_len(text);
    printf("║%s", text);
    for (int i = 0; i < pad; i++) putchar(' ');
    printf("║\n");
}

static Letter upper(Letter c)
{
    return (c >= 0x0430 && c <= 0x044F) ? c - 0x20 : c;
}

/* Одна "клеточка" с буквой: цветом (или значками, если цвета выключены) */
static void print_cell(Letter c, LetterState st, int on_keyboard)
{
    char ch[8];
    letter_to_utf8(upper(c), ch);

    if (use_color) {
        const char *col = "";
        switch (st) {
        case LET_CORRECT: col = C_GREEN;  break;
        case LET_PRESENT: col = C_YELLOW; break;
        case LET_ABSENT:  col = C_GRAY;   break;
        default: break;
        }
        printf("%s %s %s", col, ch, col[0] ? C_RESET : "");
    } else {
        switch (st) {
        case LET_CORRECT: printf("[%s]", ch); break;
        case LET_PRESENT: printf("(%s)", ch); break;
        case LET_ABSENT:
            if (on_keyboard) printf(" · ");
            else             printf(" %s ", ch);
            break;
        default: printf(" %s ", ch);
        }
    }
}

/* ---------- ввод ---------- */

int ui_read_line(const char *prompt, char *buf, size_t n)
{
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, (int)n, stdin)) return -1;

    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
    } else {                                   /* слишком длинная строка - выбрасываем хвост */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    if (len > 0 && buf[len - 1] == '\r') buf[--len] = '\0';
    return 0;
}

int ui_read_guess(const Dictionary *d, Word *out)
{
    char buf[128];
    for (;;) {
        if (ui_read_line("Ваше слово (0 - прервать раунд): ", buf, sizeof buf) != 0)
            return UI_GUESS_EOF;
        if (strcmp(buf, "0") == 0) return UI_GUESS_QUIT;

        WordStatus st = word_parse(buf, out);
        if (st != WORD_OK) {
            printf("  ! Ошибка: %s\n", word_status_message(st));
            continue;
        }
        if (!dict_contains(d, out)) {
            printf("  ! Такого слова нет в словаре.\n");
            continue;
        }
        return UI_GUESS_OK;
    }
}

/* ---------- меню ---------- */

int ui_menu(void)
{
    char buf[32], tmp[64];

    printf("\n");
    box_rule("╔", "═", "╗");
    box_line("          W O R D L E");
    box_rule("╠", "═", "╣");
    box_line("  1. Новая игра");
    box_line("  2. Статистика");
    box_line("  3. Правила");
    snprintf(tmp, sizeof tmp, "  4. Цвета: %s", use_color ? "вкл" : "выкл");
    box_line(tmp);
    box_line("  0. Выход");
    box_rule("╚", "═", "╝");

    if (ui_read_line("Ваш выбор: ", buf, sizeof buf) != 0) return UI_MENU_EOF;

    char *end;
    long v = strtol(buf, &end, 10);
    if (end == buf) return UI_MENU_INVALID;
    while (*end == ' ') end++;
    if (*end != '\0' || v < 0 || v > 4) return UI_MENU_INVALID;
    return (int)v;
}

/* ---------- игровое поле ---------- */

void ui_draw_board(const Attempt *tries, int n)
{
    printf("\n");
    for (int r = 0; r < MAX_TRIES; r++) {
        printf("  %d  ", r + 1);
        for (int i = 0; i < WORD_LEN; i++) {
            if (r < n) print_cell(tries[r].word.l[i], tries[r].state[i], 0);
            else       printf(" _ ");
            putchar(' ');
        }
        putchar('\n');
    }
    printf("\n");
}

void ui_draw_keyboard(const LetterState keys[ALPHABET_SIZE])
{
    /* Раскладка ЙЦУКЕН: индексы букв в алфавите (а=0 ... я=31) */
    static const int rows[3][12] = {
        { 9, 22, 19, 10,  5, 13,  3, 24, 25,  7, 21, 26 },
        { 20, 27,  2,  0, 15, 16, 14, 11,  4,  6, 29, -1 },
        { 31, 23, 17, 12,  8, 18, 28,  1, 30, -1, -1, -1 }
    };

    for (int r = 0; r < 3; r++) {
        printf("%*s", r * 2 + 2, "");
        for (int k = 0; k < 12 && rows[r][k] >= 0; k++) {
            int idx = rows[r][k];
            print_cell((Letter)(0x0430 + idx), keys[idx], 1);
        }
        putchar('\n');
    }

    if (use_color)
        printf("\n  " C_GREEN " А " C_RESET " на месте  "
               C_YELLOW " Б " C_RESET " есть в слове  "
               C_GRAY " В " C_RESET " нет в слове\n\n");
    else
        printf("\n  [А] на месте   (А) есть в слове   · нет в слове\n\n");
}

void ui_show_result(int won, const Word *secret, int tries_used)
{
    char buf[WORD_UTF8_BUF];
    word_to_utf8(secret, buf);
    if (won)
        printf("*** Победа! Слово угадано за %d из %d попыток. ***\n", tries_used, MAX_TRIES);
    else
        printf("*** Не получилось. Загаданное слово: %s ***\n", buf);
}

void ui_show_stats(const Stats *s)
{
    char tmp[64];
    printf("\n");
    box_rule("╔", "═", "╗");
    box_line("          СТАТИСТИКА");
    box_rule("╠", "═", "╣");
    snprintf(tmp, sizeof tmp, "  Игр сыграно:       %d", s->games);
    box_line(tmp);
    snprintf(tmp, sizeof tmp, "  Побед:             %d (%d%%)", s->wins, stats_win_percent(s));
    box_line(tmp);
    snprintf(tmp, sizeof tmp, "  Текущая серия:     %d", s->streak);
    box_line(tmp);
    snprintf(tmp, sizeof tmp, "  Рекордная серия:   %d", s->best_streak);
    box_line(tmp);
    box_rule("╚", "═", "╝");
}

void ui_show_rules(void)
{
    printf("\n"
           "Правила:\n"
           "  * Загадано слово из %d букв. У вас %d попыток.\n"
           "  * После каждой попытки буквы подсвечиваются:\n"
           "      зелёная  [А] - буква на своём месте\n"
           "      жёлтая   (А) - буква есть в слове, но стоит не там\n"
           "      серая        - такой буквы в слове нет\n"
           "  * Буква ё считается за е. Слово должно быть из словаря.\n"
           "  * Если цвета не отображаются, отключите их в меню (пункт 4).\n",
           WORD_LEN, MAX_TRIES);
}

/* ===================== Игровой раунд ===================== */

int game_play_round(const Dictionary *d, Stats *stats)
{
    const Word *secret = dict_random(d);
    Attempt tries[MAX_TRIES];
    LetterState keys[ALPHABET_SIZE];
    int n = 0, won = 0;

    memset(keys, 0, sizeof keys);
    printf("\nНовая игра! Слово из %d букв, попыток: %d.\n", WORD_LEN, MAX_TRIES);

    while (n < MAX_TRIES && !won) {
        ui_draw_board(tries, n);
        ui_draw_keyboard(keys);
        printf("ПОПЫТКА %d/%d\n", n + 1, MAX_TRIES);

        Word guess;
        int r = ui_read_guess(d, &guess);
        if (r == UI_GUESS_QUIT) {
            printf("Раунд прерван, статистика не изменена.\n");
            return GAME_ABORTED;
        }
        if (r == UI_GUESS_EOF) return GAME_EOF;

        check_guess(secret, &guess, &tries[n]);

        /* обновляем клавиатуру: подсказка может только "улучшаться" */
        for (int i = 0; i < WORD_LEN; i++) {
            int idx = letter_index(guess.l[i]);
            if (idx >= 0 && tries[n].state[i] > keys[idx])
                keys[idx] = tries[n].state[i];
        }

        won = check_is_win(&tries[n]);
        n++;
    }

    ui_draw_board(tries, n);
    ui_show_result(won, secret, n);
    stats_update(stats, won);
    return GAME_FINISHED;
}

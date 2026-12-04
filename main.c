/* Wordle на языке Си. Склейка модулей: словарь + статистика + игра + интерфейс. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "types.h"
#include "dict.h"
#include "stats.h"
#include "ui.h"

int main(int argc, char *argv[])
{
    const char *words_path = (argc > 1) ? argv[1] : WORDS_FILE;

    ui_init();
    srand((unsigned)time(NULL));

    /* --- словарь --- */
    Dictionary dict;
    int bad = 0;
    DictStatus ds = dict_load(&dict, words_path, &bad);
    if (ds != DICT_OK) {
        fprintf(stderr, "Ошибка: %s (%s).\n", dict_message(ds), words_path);
        return 1;
    }
    if (bad > 0)
        fprintf(stderr, "Внимание: пропущено битых строк в словаре: %d\n", bad);

    /* --- статистика --- */
    Stats stats;
    StatsStatus ss = stats_load(&stats, SCORES_FILE);
    if (ss == STATS_CORRUPT)
        fprintf(stderr, "Внимание: файл %s повреждён, статистика начата заново.\n", SCORES_FILE);

    /* --- главный цикл --- */
    int running = 1;
    while (running) {
        int choice = ui_menu();
        switch (choice) {
        case 1: {
            int r = game_play_round(&dict, &stats);
            if (r == GAME_EOF) { running = 0; break; }
            if (r == GAME_FINISHED && stats_save(&stats, SCORES_FILE) != 0)
                fprintf(stderr, "Не удалось сохранить статистику в %s\n", SCORES_FILE);
            break;
        }
        case 2: ui_show_stats(&stats); break;
        case 3: ui_show_rules();       break;
        case 4: ui_toggle_color();     break;
        case 0:
        case UI_MENU_EOF: running = 0; break;
        default: printf("Нет такого пункта меню. Введите число от 0 до 4.\n");
        }
    }

    dict_free(&dict);
    printf("\nДо встречи!\n");
    return 0;
}

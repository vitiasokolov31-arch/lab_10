/* stats.h - статистика и рекорды в scores.txt (Человек A) */
#ifndef STATS_H
#define STATS_H

#include "types.h"

typedef enum {
    STATS_OK = 0,
    STATS_NEW,       /* файла ещё нет - первый запуск, начинаем с нуля */
    STATS_CORRUPT    /* файл есть, но содержимое битое - начинаем с нуля */
} StatsStatus;

/* Формат файла - одна строка: "игры победы серия рекордная_серия" */
StatsStatus stats_load(Stats *s, const char *path);
int         stats_save(const Stats *s, const char *path);   /* 0 - успех */
void        stats_update(Stats *s, int won);
int         stats_win_percent(const Stats *s);

#endif

#include <stdio.h>
#include <string.h>
#include "stats.h"

StatsStatus stats_load(Stats *s, const char *path)
{
    memset(s, 0, sizeof *s);

    FILE *f = fopen(path, "r");
    if (!f) return STATS_NEW;

    char line[128];
    if (!fgets(line, sizeof line, f)) {      /* пустой файл */
        fclose(f);
        return STATS_CORRUPT;
    }
    fclose(f);

    int g, w, st, b;
    char extra;
    int n = sscanf(line, "%d %d %d %d %c", &g, &w, &st, &b, &extra);

    if (n != 4 || g < 0 || w < 0 || st < 0 || b < 0 ||
        w > g || st > b || b > w) {
        return STATS_CORRUPT;                /* буквы вместо чисел, мусор, нелогичные числа */
    }

    s->games = g;
    s->wins = w;
    s->streak = st;
    s->best_streak = b;
    return STATS_OK;
}

int stats_save(const Stats *s, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    fprintf(f, "%d %d %d %d\n", s->games, s->wins, s->streak, s->best_streak);
    return fclose(f) == 0 ? 0 : -1;
}

void stats_update(Stats *s, int won)
{
    s->games++;
    if (won) {
        s->wins++;
        s->streak++;
        if (s->streak > s->best_streak) s->best_streak = s->streak;
    } else {
        s->streak = 0;
    }
}

int stats_win_percent(const Stats *s)
{
    return s->games ? (s->wins * 100) / s->games : 0;
}

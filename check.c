#include "check.h"

void check_guess(const Word *secret, const Word *guess, Attempt *out)
{
    int used[WORD_LEN] = {0};   /* какие буквы загаданного слова уже "потрачены" */

    out->word = *guess;
    for (int i = 0; i < WORD_LEN; i++)
        out->state[i] = LET_ABSENT;

    /* Проход 1: точные совпадения */
    for (int i = 0; i < WORD_LEN; i++) {
        if (guess->l[i] == secret->l[i]) {
            out->state[i] = LET_CORRECT;
            used[i] = 1;
        }
    }

    /* Проход 2: буквы, которые есть в слове, но стоят не на своём месте */
    for (int i = 0; i < WORD_LEN; i++) {
        if (out->state[i] == LET_CORRECT) continue;
        for (int j = 0; j < WORD_LEN; j++) {
            if (!used[j] && guess->l[i] == secret->l[j]) {
                out->state[i] = LET_PRESENT;
                used[j] = 1;
                break;
            }
        }
    }
}

int check_is_win(const Attempt *a)
{
    for (int i = 0; i < WORD_LEN; i++)
        if (a->state[i] != LET_CORRECT) return 0;
    return 1;
}

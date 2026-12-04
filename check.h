/* check.h - сравнение догадки с загаданным словом (Человек B) */
#ifndef CHECK_H
#define CHECK_H

#include "types.h"

/* Заполняет out: слово и состояние каждой буквы.
   Учитывает повторяющиеся буквы (двухпроходный алгоритм). */
void check_guess(const Word *secret, const Word *guess, Attempt *out);

/* 1, если все буквы на своих местах */
int  check_is_win(const Attempt *a);

#endif

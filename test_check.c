/* Мини-тесты для модулей word и check. Запуск: make test */
#include <stdio.h>
#include <string.h>
#include "dict.h"
#include "check.h"

static int failed = 0;

static void expect_status(const char *s, WordStatus want, const char *name)
{
    Word w;
    WordStatus got = word_parse(s, &w);
    if (got != want) { printf("FAIL word_parse %-14s: ожидали %d, получили %d\n", name, want, got); failed++; }
    else               printf("ok   word_parse %s\n", name);
}

static void expect_check(const char *secret, const char *guess, const char *want)
{
    Word s, g; Attempt a; char got[WORD_LEN + 1];
    word_parse(secret, &s); word_parse(guess, &g);
    check_guess(&s, &g, &a);
    for (int i = 0; i < WORD_LEN; i++)
        got[i] = a.state[i] == LET_CORRECT ? 'C' : a.state[i] == LET_PRESENT ? 'P' : 'A';
    got[WORD_LEN] = '\0';
    if (strcmp(got, want) != 0) { printf("FAIL check %s/%s: ожидали %s, получили %s\n", secret, guess, want, got); failed++; }
    else                          printf("ok   check %s/%s -> %s\n", secret, guess, got);
}

int main(void)
{
    expect_status("кошка",   WORD_OK,       "кошка");
    expect_status("КОШКА\n", WORD_OK,       "КОШКА + перевод строки");
    expect_status("",        WORD_EMPTY,    "пустая строка");
    expect_status("   \r\n", WORD_EMPTY,    "только пробелы");
    expect_status("abcde",   WORD_BAD_CHAR, "латиница");
    expect_status("к0шка",   WORD_BAD_CHAR, "цифра внутри");
    expect_status("кот",     WORD_BAD_LEN,  "слишком короткое");
    expect_status("кошками", WORD_BAD_LEN,  "слишком длинное");

    /* C - на месте, P - есть в слове, A - нет */
    expect_check("крона", "кошка", "CPAAC");   /* второе "к" не подсвечивается */
    expect_check("банан", "ананс", "PPPPA");   /* повторяющиеся буквы */
    expect_check("крона", "крона", "CCCCC");   /* победа */
    expect_check("крона", "ккккк", "CAAAA");   /* только одно "к" засчитано */

    printf(failed ? "\nПровалено тестов: %d\n" : "\nВсе тесты пройдены.\n", failed);
    return failed ? 1 : 0;
}

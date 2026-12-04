/* dict.h - слова и словарь (Человек A) */
#ifndef DICT_H
#define DICT_H

#include "types.h"

#define WORD_UTF8_BUF (WORD_LEN * 4 + 1)

/* ---------- слово и UTF-8 ---------- */

typedef enum {
    WORD_OK = 0,
    WORD_EMPTY,        /* пустая строка                           */
    WORD_BAD_CHAR,     /* не русская буква (цифра, латиница, ...) */
    WORD_BAD_LEN       /* неверная длина                          */
} WordStatus;

/* Разбирает строку в UTF-8: обрезает пробелы и перевод строки,
   приводит к нижнему регистру, ё -> е. */
WordStatus  word_parse(const char *s, Word *out);
const char *word_status_message(WordStatus s);

void word_to_utf8(const Word *w, char *buf);      /* buf >= WORD_UTF8_BUF */
void letter_to_utf8(Letter c, char *buf);         /* buf >= 5             */
int  word_equal(const Word *a, const Word *b);

/* Индекс буквы в алфавите 0..31 (а=0, я=31) или -1 */
int  letter_index(Letter c);

/* ---------- словарь ---------- */

typedef enum {
    DICT_OK = 0,
    DICT_ERR_OPEN,        /* файл не открылся                     */
    DICT_ERR_EMPTY_FILE,  /* файл пуст (или только пустые строки) */
    DICT_ERR_NO_WORDS,    /* нет ни одного слова нужной длины     */
    DICT_ERR_MEMORY       /* не хватило памяти                    */
} DictStatus;

/* Читает файл (по одному слову в строке). Битые строки пропускает и
   считает в *bad_lines (можно передать NULL). Слова другой длины
   тихо отбрасываются. */
DictStatus  dict_load(Dictionary *d, const char *path, int *bad_lines);

const char *dict_message(DictStatus s);
const Word *dict_random(const Dictionary *d);
int         dict_contains(const Dictionary *d, const Word *w);
void        dict_free(Dictionary *d);

#endif

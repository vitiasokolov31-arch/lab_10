/* dict.c - слова (UTF-8) и словарь (Человек A) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dict.h"

/* ===================== Слово и UTF-8 ===================== */

/* Приводит код символа к строчной русской букве (ё -> е).
   Возвращает 0, если это не русская буква. */
static Letter normalize(unsigned int cp)
{
    if (cp == 0x0401 || cp == 0x0451) return 0x0435;        /* Ё, ё -> е */
    if (cp >= 0x0410 && cp <= 0x042F) return cp + 0x20;     /* А-Я -> а-я */
    if (cp >= 0x0430 && cp <= 0x044F) return cp;            /* а-я        */
    return 0;
}

WordStatus word_parse(const char *s, Word *out)
{
    const unsigned char *p = (const unsigned char *)s;
    int count = 0;

    while (*p == ' ' || *p == '\t') p++;

    size_t len = strlen((const char *)p);
    while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r' ||
                       p[len - 1] == ' '  || p[len - 1] == '\t'))
        len--;
    if (len == 0) return WORD_EMPTY;

    const unsigned char *end = p + len;
    while (p < end) {
        unsigned int cp;
        /* Нас интересуют только 2-байтовые символы (кириллица) */
        if ((p[0] & 0xE0) == 0xC0 && p + 1 < end && (p[1] & 0xC0) == 0x80) {
            cp = ((unsigned int)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
            p += 2;
        } else {
            return WORD_BAD_CHAR;   /* ASCII, обрезанный или 3-4-байтовый символ */
        }
        Letter l = normalize(cp);
        if (l == 0) return WORD_BAD_CHAR;
        if (count < WORD_LEN) out->l[count] = l;
        count++;
    }
    return (count == WORD_LEN) ? WORD_OK : WORD_BAD_LEN;
}

const char *word_status_message(WordStatus s)
{
    switch (s) {
    case WORD_OK:       return "всё в порядке";
    case WORD_EMPTY:    return "пустая строка.";
    case WORD_BAD_CHAR: return "допустимы только русские буквы (проверьте раскладку и кодировку UTF-8).";
    case WORD_BAD_LEN:  return "нужно слово ровно из 5 букв.";
    }
    return "неизвестная ошибка";
}

void letter_to_utf8(Letter c, char *buf)
{
    if (c < 0x80) {
        buf[0] = (char)c; buf[1] = '\0';
    } else if (c < 0x800) {
        buf[0] = (char)(0xC0 | (c >> 6));
        buf[1] = (char)(0x80 | (c & 0x3F));
        buf[2] = '\0';
    } else {
        buf[0] = '?'; buf[1] = '\0';
    }
}

void word_to_utf8(const Word *w, char *buf)
{
    buf[0] = '\0';
    for (int i = 0; i < WORD_LEN; i++) {
        char one[5];
        letter_to_utf8(w->l[i], one);
        strcat(buf, one);
    }
}

int word_equal(const Word *a, const Word *b)
{
    for (int i = 0; i < WORD_LEN; i++)
        if (a->l[i] != b->l[i]) return 0;
    return 1;
}

int letter_index(Letter c)
{
    if (c >= 0x0430 && c <= 0x044F) return (int)(c - 0x0430);
    return -1;
}

/* ========================= Словарь ======================== */

static int dict_add(Dictionary *d, const Word *w)
{
    if (d->count == d->capacity) {
        int cap = d->capacity ? d->capacity * 2 : 64;
        Word *tmp = realloc(d->words, (size_t)cap * sizeof(Word));
        if (!tmp) return -1;
        d->words = tmp;
        d->capacity = cap;
    }
    d->words[d->count++] = *w;
    return 0;
}

DictStatus dict_load(Dictionary *d, const char *path, int *bad_lines)
{
    d->words = NULL;
    d->count = 0;
    d->capacity = 0;
    if (bad_lines) *bad_lines = 0;

    FILE *f = fopen(path, "r");
    if (!f) return DICT_ERR_OPEN;

    char line[256];
    int line_no = 0, nonblank = 0, bad = 0;

    while (fgets(line, sizeof line, f)) {
        line_no++;
        size_t len = strlen(line);

        /* слишком длинная строка: дочитываем до конца и считаем битой */
        if (len > 0 && line[len - 1] != '\n' && !feof(f)) {
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF) { }
            nonblank++; bad++;
            if (bad <= 5)
                fprintf(stderr, "  предупреждение: %s, строка %d слишком длинная, пропущена\n", path, line_no);
            continue;
        }

        char *s = line;
        /* пропускаем BOM (EF BB BF), если файл сохранён "с BOM" */
        if (line_no == 1 && (unsigned char)s[0] == 0xEF &&
            (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
            s += 3;

        Word w;
        WordStatus st = word_parse(s, &w);
        if (st == WORD_EMPTY) continue;
        nonblank++;
        if (st == WORD_BAD_CHAR) {
            bad++;
            if (bad <= 5)
                fprintf(stderr, "  предупреждение: %s, строка %d пропущена (недопустимые символы)\n", path, line_no);
            continue;
        }
        if (st == WORD_BAD_LEN) continue;        /* другая длина - просто не берём */
        if (dict_contains(d, &w)) continue;      /* дубликат */
        if (dict_add(d, &w) != 0) {
            fclose(f);
            dict_free(d);
            return DICT_ERR_MEMORY;
        }
    }
    fclose(f);

    if (bad_lines) *bad_lines = bad;
    if (nonblank == 0) return DICT_ERR_EMPTY_FILE;
    if (d->count == 0) return DICT_ERR_NO_WORDS;
    return DICT_OK;
}

const char *dict_message(DictStatus s)
{
    switch (s) {
    case DICT_OK:             return "ok";
    case DICT_ERR_OPEN:       return "не удалось открыть файл со словами";
    case DICT_ERR_EMPTY_FILE: return "файл со словами пуст";
    case DICT_ERR_NO_WORDS:   return "в файле нет ни одного подходящего слова из 5 русских букв";
    case DICT_ERR_MEMORY:     return "не хватило памяти";
    }
    return "неизвестная ошибка";
}

const Word *dict_random(const Dictionary *d)
{
    if (d->count == 0) return NULL;
    return &d->words[rand() % d->count];
}

int dict_contains(const Dictionary *d, const Word *w)
{
    for (int i = 0; i < d->count; i++)
        if (word_equal(&d->words[i], w)) return 1;
    return 0;
}

void dict_free(Dictionary *d)
{
    free(d->words);
    d->words = NULL;
    d->count = d->capacity = 0;
}

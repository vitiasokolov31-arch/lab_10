/* types.h - общие типы проекта. Меняем только по договорённости обоих участников! */
#ifndef TYPES_H
#define TYPES_H

#define WORD_LEN       5      /* длина загаданного слова (в буквах)  */
#define MAX_TRIES      6      /* число попыток                       */
#define ALPHABET_SIZE  32     /* а..я без ё (ё заменяется на е)      */
#define WORDS_FILE     "words.txt"
#define SCORES_FILE    "scores.txt"

/* Буква хранится как код Юникода (кириллица в UTF-8 занимает 2 байта,
   поэтому обычный char для неё не подходит). */
typedef unsigned int Letter;

typedef struct {
    Letter l[WORD_LEN];
} Word;

/* Состояние буквы. Порядок важен: чем больше число, тем "ценнее" подсказка
   (используется для клавиатуры). */
typedef enum {
    LET_UNKNOWN = 0,   /* ещё не использовалась (только для клавиатуры) */
    LET_ABSENT  = 1,   /* такой буквы в слове нет                       */
    LET_PRESENT = 2,   /* буква есть, но не на этом месте               */
    LET_CORRECT = 3    /* буква на своём месте                          */
} LetterState;

/* Одна попытка: слово + состояние каждой буквы */
typedef struct {
    Word        word;
    LetterState state[WORD_LEN];
} Attempt;

/* Словарь (динамический массив слов) */
typedef struct {
    Word *words;
    int   count;
    int   capacity;
} Dictionary;

/* Статистика игрока (хранится в scores.txt) */
typedef struct {
    int games;
    int wins;
    int streak;        /* текущая серия побед  */
    int best_streak;   /* рекордная серия      */
} Stats;

#endif

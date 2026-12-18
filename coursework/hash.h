#ifndef COURSEWORK_HASH_H
#define COURSEWORK_HASH_H
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t a, b; } Params;
typedef struct {
    size_t n;
    Params h;
    int *heads, *next, *keys;
} Chain;
typedef struct {
    size_t size;
    Params h;
    int *slots;
} Level;
typedef struct {
    size_t n, cells, first_tries, second_tries;
    Params h;
    Level *levels;
} Fks;

/* Для bucket требуются допустимый ключ и ненулевое m.
   Перед build таблица должна быть обнулена или освобождена.
   Результат build: 1 при успехе, 0 при ошибке. */
size_t bucket(Params h, int key, size_t m);
int chain_build(Chain *t, const int *keys, size_t n, uint64_t seed);
int chain_has(const Chain *t, int key);
void chain_free(Chain *t);
int fks_build(Fks *t, const int *keys, size_t n, uint64_t seed);
int fks_has(const Fks *t, int key);
void fks_free(Fks *t);
#endif

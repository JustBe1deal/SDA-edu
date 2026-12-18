#include "hash.h"
#include <stdlib.h>

#define PRIME UINT32_C(2147483647)

static int valid(int key) {
    return key >= 0 && (uint64_t)key < PRIME;
}

size_t bucket(Params h, int key, size_t m) {
    return (((uint64_t)h.a * (uint32_t)key + h.b) % PRIME) % m;
}

/* SplitMix64. Отбрасываем начало диапазона, чтобы число оставшихся
   значений было кратно bound и остатки встречались одинаково часто. */
static uint32_t draw(uint64_t *state, uint32_t bound) {
    uint64_t x, threshold = (UINT64_C(0) - bound) % bound;
    do {
        *state += UINT64_C(0x9e3779b97f4a7c15);
        x = *state;
        x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
        x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
        x ^= x >> 31;
    } while (x < threshold);
    return (uint32_t)(x % bound);
}

static Params parameters(uint64_t *state) {
    Params h;
    h.a = 1 + draw(state, PRIME - 1);
    h.b = draw(state, PRIME);
    return h;
}

static void clear_slots(int *slots, size_t n) {
    for (size_t i = 0; i < n; ++i) slots[i] = -1;
}

int chain_has(const Chain *t, int key) {
    if (!t->n || !valid(key)) return 0;
    int i = t->heads[bucket(t->h, key, t->n)];
    while (i != -1 && t->keys[i] != key) i = t->next[i];
    return i != -1;
}

void chain_free(Chain *t) {
    free(t->heads);
    free(t->keys);
    free(t->next);
    *t = (Chain){0};
}

static int group_keys(Chain *t, const int *keys, size_t n, Params h) {
    if (!n) return 1;
    if (!keys || n > PRIME || n > SIZE_MAX / sizeof(int)) return 0;
    t->n = n;
    t->h = h;
    t->heads = malloc(n * sizeof(int));
    t->keys = malloc(n * sizeof(int));
    t->next = malloc(n * sizeof(int));
    if (!t->heads || !t->keys || !t->next) goto fail;
    clear_slots(t->heads, n);
    for (size_t i = 0; i < n; ++i) {
        if (!valid(keys[i]) || chain_has(t, keys[i])) goto fail;
        size_t j = bucket(t->h, keys[i], n);
        t->keys[i] = keys[i];
        t->next[i] = t->heads[j];
        t->heads[j] = (int)i;
    }
    return 1;
fail:
    chain_free(t);
    return 0;
}

int chain_build(Chain *t, const int *keys, size_t n, uint64_t seed) {
    return group_keys(t, keys, n, parameters(&seed));
}

void fks_free(Fks *t) {
    for (size_t i = 0; i < t->n; ++i) free(t->levels[i].slots);
    free(t->levels);
    *t = (Fks){0};
}

/* Цепочка задаёт все ключи одной корзины. При коллизии пробуем
   другую функцию только для этой корзины. */
static int fill_level(Level *level, const Chain *groups, int head,
                      uint64_t *seed, size_t *tries) {
    if (!level->size) return 1;
    if (level->size > SIZE_MAX / sizeof(int)) return 0;
    level->slots = malloc(level->size * sizeof(int));
    if (!level->slots) return 0;
    for (;;) {
        ++*tries;
        level->h = parameters(seed);
        clear_slots(level->slots, level->size);
        int i = head;
        for (; i != -1; i = groups->next[i]) {
            int key = groups->keys[i];
            size_t pos = bucket(level->h, key, level->size);
            if (level->slots[pos] != -1) break;
            level->slots[pos] = key;
        }
        if (i == -1) return 1;
    }
}

int fks_build(Fks *t, const int *keys, size_t n, uint64_t seed) {
    if (!n) return 1;
    if (n > PRIME || n > SIZE_MAX / sizeof(Level)) return 0;
    t->levels = calloc(n, sizeof(Level));
    if (!t->levels) return 0;
    t->n = n;
    Chain groups = {0};
    for (;;) {
        ++t->first_tries;
        /* Построение цепочек одновременно проверяет уникальность ключей. */
        t->h = parameters(&seed);
        if (!group_keys(&groups, keys, n, t->h)) goto fail;
        uint64_t sum = 0;
        for (size_t j = 0; j < n; ++j) {
            uint64_t k = 0;
            for (int i = groups.heads[j]; i != -1; i = groups.next[i]) ++k;
            sum += k * k;
            t->levels[j].size = (size_t)(k * k);
        }
        if (sum <= 4 * (uint64_t)n && sum <= SIZE_MAX) {
            t->cells = (size_t)sum;
            break;
        }
        chain_free(&groups);
    }
    for (size_t j = 0; j < n; ++j) {
        if (!fill_level(&t->levels[j], &groups, groups.heads[j],
                        &seed, &t->second_tries)) goto fail;
    }
    chain_free(&groups);
    return 1;
fail:
    chain_free(&groups);
    fks_free(t);
    return 0;
}

int fks_has(const Fks *t, int key) {
    if (!t->n || !valid(key)) return 0;
    const Level *level = &t->levels[bucket(t->h, key, t->n)];
    /* Посторонний ключ тоже может попасть в занятую ячейку. */
    return level->size && level->slots[bucket(level->h, key, level->size)] == key;
}

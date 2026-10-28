#include "rtree.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif
#define TOTAL 100000
#define QUERIES 1000000
static volatile uint64_t checksum;
static uint32_t state = 123456789u;
static uint32_t rnd(void) { state ^= state << 13; state ^= state >> 17; state ^= state << 5; return state; }
static double seconds(void)
{
#ifdef _WIN32
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t);
    return (double)t.QuadPart / (double)f.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + t.tv_nsec / 1e9;
#endif
}
int main(void)
{
    char (*words)[31] = malloc(TOTAL * sizeof(*words));
    unsigned *queries = malloc(QUERIES * sizeof(*queries));
    struct rtree *root = rtree_create();
    int i, n;
    if (!words || !queries || !root) { fprintf(stderr, "Allocation failed\n"); free(words); free(queries); rtree_free(root); return 1; }
    /* Первые четыре буквы кодируют индекс, гарантируя уникальность.
       Остальная часть и длина выбираются псевдослучайно. */
    for (i = 0; i < TOTAL; ++i) {
        int j, length = 6 + (int)(rnd() % 25), x = i;
        for (j = 0; j < 4; ++j) { words[i][j] = (char)('a' + x % 26); x /= 26; }
        for (; j < length; ++j) words[i][j] = (char)('a' + rnd() % 26);
        words[i][length] = '\0';
    }
    puts("elements,lookup_seconds");
    for (n = 10000; n <= TOTAL; n += 10000) {
        double start, elapsed;
        for (i = n - 10000; i < n; ++i)
            if (!rtree_insert(root, words[i], (uint32_t)i)) {
                fprintf(stderr, "Insert failed at %d\n", i); rtree_free(root); free(words); free(queries); return 1;
            }
        /* Выбор случайных существующих ключей происходит до запуска таймера. */
        for (i = 0; i < QUERIES; ++i) queries[i] = rnd() % (unsigned)n;
        start = seconds();
        for (i = 0; i < QUERIES; ++i) {
            struct rtree *found = rtree_lookup(root, words[queries[i]]);
            if (!found) { fprintf(stderr, "Missing key\n"); rtree_free(root); free(words); free(queries); return 1; }
            checksum += found->value;
        }
        elapsed = seconds() - start;
        printf("%d,%.12f\n", n, elapsed / QUERIES);
    }
    rtree_free(root); free(words); free(queries);
    return 0;
}

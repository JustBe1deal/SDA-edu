#include "hash.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
static double now(void) {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return (double)t.QuadPart / f.QuadPart;
}
#else
#include <time.h>
static double now(void) {
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return t.tv_sec + t.tv_nsec / 1e9;
}
#endif
#define RUNS 5
#define QUERIES 500000
static uint64_t state;
static uint32_t random32(void) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return (uint32_t)state;
}
static int compare_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}
static double median(double *values) {
    qsort(values, RUNS, sizeof *values, compare_double);
    return values[RUNS / 2];
}
int main(void) {
    const size_t sizes[] = {1000, 10000, 100000, 500000};
    size_t s, run, i;
    puts("n,algorithm,build_ms,hit_ns,miss_ns,fks_sum_squares,max_chain");
    for (s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
        size_t n = sizes[s], squares = 0, max_chain = 0;
        int *keys = malloc(n * sizeof *keys);
        int *hits = malloc(QUERIES * sizeof *hits);
        int *misses = malloc(QUERIES * sizeof *misses);
        double build[2][RUNS], hit[2][RUNS], miss[2][RUNS];
        if (!keys || !hits || !misses) return 1;
        for (run = 0; run < RUNS; ++run) {
            Chain chain = {0};
            Fks fks = {0};
            double start;
            size_t max = 0;
            // Повторяемый порядок вставок и запросов для обеих таблиц.
            state = 12345 + run;
            for (i = 0; i < n; ++i)
                keys[i] = (int)(2 * i);
            for (i = n; i > 1; --i) {
                size_t j = random32() % i;
                int tmp = keys[i - 1];
                keys[i - 1] = keys[j];
                keys[j] = tmp;
            }
            // Чётные ключи есть в таблице, соседние нечётные гарантированно
            // отсутствуют.
            for (i = 0; i < QUERIES; ++i) {
                hits[i] = keys[random32() % n];
                misses[i] = hits[i] + 1;
            }
            start = now();
            if (!chain_build(&chain, keys, n, 100 + run)) return 1;
            build[0][run] = (now() - start) * 1000;
            start = now();
            if (!fks_build(&fks, keys, n, 100 + run)) return 1;
            build[1][run] = (now() - start) * 1000;
            for (i = 0; i < n; ++i) {
                size_t length = 0;
                int p;
                for (p = chain.heads[i]; p != -1; p = chain.next[p])
                    ++length;
                if (length > max) max = length;
            }
            if (max > max_chain) max_chain = max;
            if (fks.cells > squares) squares = fks.cells;
            start = now();
            for (i = 0; i < QUERIES; ++i)
                if (!chain_has(&chain, hits[i])) return 2;
            hit[0][run] = (now() - start) * 1e9 / QUERIES;
            start = now();
            for (i = 0; i < QUERIES; ++i)
                if (!fks_has(&fks, hits[i])) return 2;
            hit[1][run] = (now() - start) * 1e9 / QUERIES;
            start = now();
            for (i = 0; i < QUERIES; ++i)
                if (chain_has(&chain, misses[i])) return 2;
            miss[0][run] = (now() - start) * 1e9 / QUERIES;
            start = now();
            for (i = 0; i < QUERIES; ++i)
                if (fks_has(&fks, misses[i])) return 2;
            miss[1][run] = (now() - start) * 1e9 / QUERIES;
            chain_free(&chain);
            fks_free(&fks);
        }
        printf("%zu,chain,%.3f,%.2f,%.2f,0,%zu\n", n, median(build[0]),
               median(hit[0]), median(miss[0]), max_chain);
        printf("%zu,fks,%.3f,%.2f,%.2f,%zu,0\n", n, median(build[1]), median(hit[1]),
               median(miss[1]), squares);
        free(keys);
        free(hits);
        free(misses);
    }
    return 0;
}

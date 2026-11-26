#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "fibheap.h"
#include "minheap.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

enum { MIN_KEY = 10000, MAX_KEY = 200000, MAX_SIZE = 200000, SAMPLES = 21 };

static int keys[MAX_SIZE];
static int lower_keys[MAX_SIZE];

static double seconds(void)
{
#ifdef _WIN32
    LARGE_INTEGER ticks;
    static LARGE_INTEGER frequency;
    if (frequency.QuadPart == 0) {
        QueryPerformanceFrequency(&frequency);
    }
    QueryPerformanceCounter(&ticks);
    return (double)ticks.QuadPart / (double)frequency.QuadPart;
#else
    struct timespec ticks;
    clock_gettime(CLOCK_MONOTONIC, &ticks);
    return (double)ticks.tv_sec + (double)ticks.tv_nsec / 1e9;
#endif
}

static void generate_keys(void)
{
    uint32_t state = UINT32_C(123456789);
    for (size_t i = 0; i < MAX_SIZE; ++i) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        keys[i] = MIN_KEY + (int)(state % (MAX_KEY - MIN_KEY + 1));
        /* Новый диапазон отрицательный, значит исходный ключ нельзя найти
           среди уже обработанных элементов, даже когда есть повторы. */
        lower_keys[i] = keys[i] - (MAX_KEY + 1);
    }
}

static bool measure_binary(size_t n, bool all, bool decrease, double *elapsed)
{
    struct minheap *heap = minheap_create();
    if (!heap) {
        return false;
    }
    for (size_t i = 0; i < n; ++i) {
        if (!minheap_insert(heap, keys[i], NULL)) {
            minheap_free(heap);
            return false;
        }
    }

    size_t first = all ? 0 : n - 1;
    size_t count = all ? n : 1;
    struct minheap *result = heap;
    double start = seconds();
    if (decrease) {
        for (size_t i = first; i < n && result; ++i) {
            result = minheap_decrease_key(heap, keys[i], lower_keys[i]);
        }
    } else {
        for (size_t i = 0; i < count && result; ++i) {
            result = minheap_extractmin(heap);
        }
    }
    *elapsed = seconds() - start;
    bool ok = result && minheap_size(heap) == (decrease ? n : n - count);
    minheap_free(heap);
    return ok;
}

static bool measure_fibonacci(size_t n, bool all, bool decrease, double *elapsed)
{
    struct fibheap *heap = NULL;
    struct fibheap **nodes = decrease ? malloc(n * sizeof(*nodes)) : NULL;
    if (decrease && !nodes) {
        return false;
    }
    for (size_t i = 0; i < n; ++i) {
        struct fibheap *result = decrease
            ? fibheap_insert_with_node(heap, keys[i], NULL, &nodes[i])
            : fibheap_insert(heap, keys[i], NULL);
        if (!result) {
            fibheap_free(heap);
            free(nodes);
            return false;
        }
        heap = result;
    }

    size_t first = all ? 0 : n - 1;
    size_t count = all ? n : 1;
    double start = seconds();
    if (decrease) {
        for (size_t i = first; i < n; ++i) {
            heap = fibheap_decrease_key(heap, nodes[i], lower_keys[i]);
        }
    } else {
        for (size_t i = 0; i < count; ++i) {
            heap = fibheap_extractmin(heap);
        }
    }
    *elapsed = seconds() - start;
    bool ok = (heap == NULL) == (!decrease && all);
    fibheap_free(heap);
    free(nodes);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 2 || (argv[1][0] != '1' && argv[1][0] != '2') || argv[1][1]) {
        fprintf(stderr, "Usage: bench <1|2>\n");
        return EXIT_FAILURE;
    }
    bool all = argv[1][0] == '2';
    size_t samples = all ? 1 : SAMPLES;
    generate_keys();
    (void)seconds(); /* Инициализируем таймер до первого замера. */

    puts("elements,minheap_extractmin_seconds,fibheap_extractmin_seconds,"
         "minheap_decrease_key_seconds,fibheap_decrease_key_seconds");
    for (size_t n = 50000; n <= MAX_SIZE; n += 50000) {
        double totals[4] = {0};
        for (size_t sample = 0; sample < samples; ++sample) {
            double elapsed[4];
            /* У каждой операции своя свежая куча с теми же ключами. */
            if (!measure_binary(n, all, false, &elapsed[0])
                || !measure_fibonacci(n, all, false, &elapsed[1])
                || !measure_binary(n, all, true, &elapsed[2])
                || !measure_fibonacci(n, all, true, &elapsed[3])) {
                fprintf(stderr, "Benchmark failed at %zu elements\n", n);
                return EXIT_FAILURE;
            }
            for (size_t column = 0; column < 4; ++column) {
                totals[column] += elapsed[column];
            }
        }
        printf("%zu,%.12f,%.12f,%.12f,%.12f\n", n,
               totals[0] / (double)samples, totals[1] / (double)samples,
               totals[2] / (double)samples, totals[3] / (double)samples);
        fflush(stdout);
    }
    return EXIT_SUCCESS;
}

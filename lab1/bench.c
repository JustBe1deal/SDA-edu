/*
 * Экспериментальное исследование из методички: заполняет Таблицу 1
 * (rbtree_lookup / bstree_lookup) и Таблицу 2 (rbtree_max / bstree_max)
 * для среднего и худшего случая, для количества элементов
 * 20000, 40000, ..., 200000.
 *
 * Средний случай  -- ключи это псевдослучайные числа из [10000, 1000000].
 * Худший случай   -- ключи вставляются по возрастанию.
 * Элемент для lookup -- последний добавленный ключ (как требует методичка).
 *
 * Так как одна операция lookup/max занимает микросекунды -- меньше, чем
 * разрешение большинства таймеров -- каждую операцию повторяют много раз
 * подряд и делят суммарное время на число повторов. Число повторов
 * подбирается автоматически: удваивается, пока суммарное время серии не
 * достигнет MIN_DURATION секунд.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "bstree.h"
#include "rbtree.h"

#define N_ROWS 10
#define ROW_STEP 20000
#define KEY_MIN 10000
#define KEY_MAX 1000000
#define MIN_DURATION 0.2

/* используется, чтобы компилятор не выкинул "неиспользуемый" результат
 * lookup/max при агрессивной оптимизации */
static volatile long g_checksum = 0;

static double now_seconds(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int have_freq = 0;
    LARGE_INTEGER counter;

    if (!have_freq) {
        QueryPerformanceFrequency(&freq);
        have_freq = 1;
    }
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
#endif
}

static double measure_bstree_lookup(struct bstree *root, int key)
{
    long reps = 1;
    double elapsed;

    for (;;) {
        long i;
        double t0 = now_seconds();
        for (i = 0; i < reps; i++)
            g_checksum += (bstree_lookup(root, key) != NULL);
        elapsed = now_seconds() - t0;
        if (elapsed >= MIN_DURATION)
            break;
        reps *= 2;
    }
    return elapsed / (double)reps;
}

static double measure_rbtree_lookup(struct rbtree *root, int key)
{
    long reps = 1;
    double elapsed;

    for (;;) {
        long i;
        double t0 = now_seconds();
        for (i = 0; i < reps; i++)
            g_checksum += (rbtree_lookup(root, key) != NULL);
        elapsed = now_seconds() - t0;
        if (elapsed >= MIN_DURATION)
            break;
        reps *= 2;
    }
    return elapsed / (double)reps;
}

static double measure_bstree_max(struct bstree *root)
{
    long reps = 1;
    double elapsed;

    for (;;) {
        long i;
        double t0 = now_seconds();
        for (i = 0; i < reps; i++)
            g_checksum += (bstree_max(root) != NULL);
        elapsed = now_seconds() - t0;
        if (elapsed >= MIN_DURATION)
            break;
        reps *= 2;
    }
    return elapsed / (double)reps;
}

static double measure_rbtree_max(struct rbtree *root)
{
    long reps = 1;
    double elapsed;

    for (;;) {
        long i;
        double t0 = now_seconds();
        for (i = 0; i < reps; i++)
            g_checksum += (rbtree_max(root) != NULL);
        elapsed = now_seconds() - t0;
        if (elapsed >= MIN_DURATION)
            break;
        reps *= 2;
    }
    return elapsed / (double)reps;
}

struct row {
    int n;
    double bst_lookup_avg, rb_lookup_avg, bst_lookup_worst, rb_lookup_worst;
    double bst_max_avg, rb_max_avg, bst_max_worst, rb_max_worst;
};

int main(void)
{
    struct row rows[N_ROWS];
    int r;

    srand(42);

    for (r = 0; r < N_ROWS; r++) {
        int n = (r + 1) * ROW_STEP;
        struct bstree *bst_avg = NULL, *bst_worst = NULL;
        struct rbtree *rb_avg = NULL, *rb_worst = NULL;
        int last_avg = 0, last_worst;
        int i;

        fprintf(stderr, "n = %d ...\n", n);

        /* средний случай: одна и та же случайная последовательность
         * идёт и в bstree, и в rbtree, чтобы сравнение было честным */
        for (i = 0; i < n; i++) {
            int key = KEY_MIN + rand() % (KEY_MAX - KEY_MIN + 1);
            bst_avg = bstree_add(bst_avg, key, NULL);
            rb_avg = rbtree_add(rb_avg, key, NULL);
            last_avg = key;
        }

        /* худший случай: вставка по возрастанию */
        last_worst = n;
        for (i = 1; i <= n; i++) {
            bst_worst = bstree_add(bst_worst, i, NULL);
            rb_worst = rbtree_add(rb_worst, i, NULL);
        }

        rows[r].n = n;
        rows[r].bst_lookup_avg = measure_bstree_lookup(bst_avg, last_avg);
        rows[r].rb_lookup_avg = measure_rbtree_lookup(rb_avg, last_avg);
        rows[r].bst_lookup_worst = measure_bstree_lookup(bst_worst, last_worst);
        rows[r].rb_lookup_worst = measure_rbtree_lookup(rb_worst, last_worst);

        rows[r].bst_max_avg = measure_bstree_max(bst_avg);
        rows[r].rb_max_avg = measure_rbtree_max(rb_avg);
        rows[r].bst_max_worst = measure_bstree_max(bst_worst);
        rows[r].rb_max_worst = measure_rbtree_max(rb_worst);

        bstree_free(bst_avg);
        bstree_free(bst_worst);
        rbtree_free(rb_avg);
        rbtree_free(rb_worst);
    }

    printf("Таблица 1. Поиск элемента (bstree_lookup / rbtree_lookup)\n");
    printf("%-4s %-12s %14s %14s %14s %14s\n",
           "#", "Кол-во эл.", "bst avg, с", "rb avg, с", "bst worst, с", "rb worst, с");
    for (r = 0; r < N_ROWS; r++) {
        printf("%-4d %-12d %14.9f %14.9f %14.9f %14.9f\n",
               r + 1, rows[r].n,
               rows[r].bst_lookup_avg, rows[r].rb_lookup_avg,
               rows[r].bst_lookup_worst, rows[r].rb_lookup_worst);
    }

    printf("\nТаблица 2. Поиск максимума (bstree_max / rbtree_max)\n");
    printf("%-4s %-12s %14s %14s %14s %14s\n",
           "#", "Кол-во эл.", "bst avg, с", "rb avg, с", "bst worst, с", "rb worst, с");
    for (r = 0; r < N_ROWS; r++) {
        printf("%-4d %-12d %14.9f %14.9f %14.9f %14.9f\n",
               r + 1, rows[r].n,
               rows[r].bst_max_avg, rows[r].rb_max_avg,
               rows[r].bst_max_worst, rows[r].rb_max_worst);
    }

    {
        FILE *f1 = fopen("table1.csv", "w");
        FILE *f2 = fopen("table2.csv", "w");

        if (f1) {
            fprintf(f1, "#,Кол-во элементов,bstree_lookup avg,rbtree_lookup avg,bstree_lookup worst,rbtree_lookup worst\n");
            for (r = 0; r < N_ROWS; r++)
                fprintf(f1, "%d,%d,%.9f,%.9f,%.9f,%.9f\n", r + 1, rows[r].n,
                        rows[r].bst_lookup_avg, rows[r].rb_lookup_avg,
                        rows[r].bst_lookup_worst, rows[r].rb_lookup_worst);
            fclose(f1);
        }
        if (f2) {
            fprintf(f2, "#,Кол-во элементов,bstree_max avg,rbtree_max avg,bstree_max worst,rbtree_max worst\n");
            for (r = 0; r < N_ROWS; r++)
                fprintf(f2, "%d,%d,%.9f,%.9f,%.9f,%.9f\n", r + 1, rows[r].n,
                        rows[r].bst_max_avg, rows[r].rb_max_avg,
                        rows[r].bst_max_worst, rows[r].rb_max_worst);
            fclose(f2);
        }
        fprintf(stderr, "\ntable1.csv и table2.csv записаны в текущую папку.\n");
    }

    fprintf(stderr, "(checksum=%ld, игнорировать -- нужен только чтобы измерения не были оптимизированы компилятором)\n", g_checksum);
    return 0;
}

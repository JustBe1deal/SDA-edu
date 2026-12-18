#include "hash.h"
#include <stdio.h>

int main(void) {
    int keys[] = {0, 5, 10, 15, 2147483646};
    int queries[] = {0, 10, 11, 2147483646};
    const size_t n = sizeof keys / sizeof keys[0];
    const uint64_t seed = 25;
    Chain chain = {0};
    Fks fks = {0};

    if (!chain_build(&chain, keys, n, seed) || !fks_build(&fks, keys, n, seed)) {
        fprintf(stderr, "Ошибка построения таблицы\n");
        chain_free(&chain);
        fks_free(&fks);
        return 1;
    }

    // Индексы в next позволяют пройти корзину от последней вставки к первой.
    puts("Цепочки:");
    for (size_t j = 0; j < n; ++j) {
        printf("  %zu:", j);
        for (int i = chain.heads[j]; i != -1; i = chain.next[i])
            printf(" %d", chain.keys[i]);
        puts("");
    }

    printf("FKS: %zu ячеек второго уровня\n", fks.cells);
    for (size_t i = 0; i < n; ++i) {
        size_t j = bucket(fks.h, keys[i], n);
        const Level *level = &fks.levels[j];
        size_t pos = bucket(level->h, keys[i], level->size);
        printf("  %d -> [%zu][%zu]\n", keys[i], j, pos);
    }

    for (size_t i = 0; i < sizeof queries / sizeof queries[0]; ++i)
        printf("%d: цепочки=%d FKS=%d\n", queries[i], chain_has(&chain, queries[i]),
               fks_has(&fks, queries[i]));
    chain_free(&chain);
    fks_free(&fks);
    return 0;
}

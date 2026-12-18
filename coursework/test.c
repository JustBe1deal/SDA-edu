#include "hash.h"
#include <assert.h>
#include <stdio.h>

static void check(const int *keys, size_t n) {
    Chain chain = {0};
    Fks fks = {0};
    size_t i;
    assert(chain_build(&chain, keys, n, 25));
    assert(fks_build(&fks, keys, n, 25));
    assert(fks.cells <= 4 * n);
    size_t occupied = 0;
    for (i = 0; i < n; ++i) {
        const Level *level = &fks.levels[i];
        for (size_t j = 0; j < level->size; ++j)
            if (level->slots[j] != -1) ++occupied;
    }
    assert(occupied == n);
    assert(!chain_has(&chain, -1) && !fks_has(&fks, -1));
    for (i = 0; i < n; ++i) {
        assert(chain_has(&chain, keys[i]));
        assert(fks_has(&fks, keys[i]));
    }
    for (i = 0; i < 10000; ++i) {
        size_t j;
        int expected = 0;
        for (j = 0; j < n; ++j)
            if (keys[j] == (int)i) expected = 1;
        assert(chain_has(&chain, (int)i) == expected);
        assert(fks_has(&fks, (int)i) == expected);
    }
    chain_free(&chain);
    fks_free(&fks);
}

static void reject(const int *keys, size_t n) {
    Chain chain = {0};
    Fks fks = {0};
    assert(!chain_build(&chain, keys, n, 25));
    assert(!fks_build(&fks, keys, n, 25));
    chain_free(&chain);
    fks_free(&fks);
}
int main(void) {
    reject(NULL, 1);
    reject((int[]){5, 2, 5}, 3);
    reject((int[]){0, -1}, 2);
    reject((int[]){2147483647}, 1);
    int many[1000];
    for (int i = 0; i < 1000; ++i)
        many[i] = 7 * i;
    check(many, 1000);
    int keys[] = {0, 1, 42, 100, 2147483646};
    int one[] = {2147483646};
    check(NULL, 0);
    check(one, 1);
    check(keys, sizeof keys / sizeof keys[0]);
    puts("Все проверки пройдены");
    return 0;
}

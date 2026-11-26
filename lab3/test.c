#include "fibheap.h"
#include "minheap.h"

#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_binary_edges(void)
{
    struct minheap *heap = minheap_create();
    assert(heap && minheap_size(heap) == 0);
    assert(!minheap_min(heap) && !minheap_extractmin(heap));
    assert(!minheap_decrease_key(heap, 5, 0) && !minheap_delete(heap, 5));

    char value[] = "original";
    assert(minheap_insert(heap, INT_MAX, value) == heap);
    value[0] = 'X';
    assert(minheap_key(minheap_min(heap)) == INT_MAX);
    assert(strcmp(minheap_value(minheap_min(heap)), "original") == 0);
    assert(minheap_decrease_key(heap, INT_MAX, INT_MAX) == heap);
    assert(minheap_insert(heap, INT_MIN, NULL) == heap);
    assert(minheap_insert(heap, INT_MIN, NULL) == heap);
    assert(!minheap_decrease_key(heap, INT_MIN, 0));
    assert(minheap_delete(heap, INT_MAX) == heap);
    assert(!minheap_delete(heap, INT_MAX));
    assert(minheap_size(heap) == 2);
    assert(minheap_key(minheap_min(heap)) == INT_MIN);
    assert(!minheap_value(minheap_min(heap)));
    assert(minheap_delete(heap, INT_MIN) == heap);
    assert(minheap_key(minheap_min(heap)) == INT_MIN);
    assert(minheap_extractmin(heap) == heap);
    assert(!minheap_min(heap) && minheap_size(heap) == 0);
    minheap_free(heap);
    minheap_free(NULL);
}

static void test_fibonacci_edges(void)
{
    struct fibheap *left = NULL;
    struct fibheap *right = NULL;
    struct fibheap *old_max = NULL;
    char value[] = "original";

    assert(!fibheap_min(NULL) && !fibheap_extractmin(NULL));
    assert(!fibheap_delete(NULL, 5) && !fibheap_union(NULL, NULL));
    left = fibheap_insert(left, INT_MIN, NULL);
    left = fibheap_insert(left, INT_MIN, NULL);
    right = fibheap_insert_with_node(right, INT_MAX, value, &old_max);
    assert(left && right && right == old_max);
    value[0] = 'X';
    assert(strcmp(fibheap_value(old_max), "original") == 0);
    assert(fibheap_union(NULL, left) == left);
    assert(fibheap_union(right, NULL) == right);
    struct fibheap *heap = fibheap_union(left, right);
    assert(fibheap_key(fibheap_min(heap)) == INT_MIN);
    assert(!fibheap_value(fibheap_min(heap)));
    assert(fibheap_delete(heap, 123) == heap);
    assert(fibheap_decrease_key(heap, NULL, 0) == heap);
    assert(fibheap_decrease_key(heap, heap, 0) == heap);
    heap = fibheap_delete(heap, INT_MIN);
    assert(fibheap_key(heap) == INT_MIN);
    heap = fibheap_delete(heap, INT_MAX);
    assert(fibheap_key(heap) == INT_MIN);
    assert(!fibheap_extractmin(heap));

    left = fibheap_insert(NULL, 5, NULL);
    right = fibheap_insert_with_node(NULL, 10, value, &old_max);
    assert(left && right);
    heap = fibheap_union(left, right);
    heap = fibheap_decrease_key(heap, old_max, 0);
    assert(heap == old_max && fibheap_key(heap) == 0);
    assert(fibheap_decrease_key(heap, heap, 0) == heap);
    fibheap_free(heap);
    fibheap_free(NULL);
}

static void test_fibonacci_cascade(void)
{
    struct fibheap *heap = NULL;
    struct fibheap *nodes[9];
    for (int key = 0; key < 9; ++key) {
        heap = fibheap_insert_with_node(heap, key, NULL, &nodes[key]);
        assert(heap);
    }

    /* После консолидации 5 находится под 1, а 6 и 7 — дети 5.
       Первый cut помечает 5, второй вынуждает отрезать его от 1. */
    heap = fibheap_extractmin(heap);
    assert(heap == nodes[1]);
    heap = fibheap_decrease_key(heap, nodes[6], -1);
    assert(heap == nodes[6]);
    heap = fibheap_decrease_key(heap, nodes[7], -2);
    assert(heap == nodes[7]);

    const int expected[] = {-2, -1, 1, 2, 3, 4, 5, 8};
    for (size_t i = 0; i < sizeof expected / sizeof expected[0]; ++i) {
        assert(fibheap_min(heap) && fibheap_key(heap) == expected[i]);
        heap = fibheap_extractmin(heap);
    }
    assert(!heap);
}

/* Независимый эталон хранит ключи в обычном массиве без свойств кучи. */
enum { CAPACITY = 512, ABSENT_KEY = 64 };

struct entry {
    struct fibheap *node;
    int key;
};

static uint32_t random_state = UINT32_C(72348731);

static uint32_t next_random(void)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    return random_state;
}

static void check_minimum(struct minheap *binary, struct fibheap *fib,
                          const struct entry *entries, size_t count)
{
    assert(minheap_size(binary) == count);
    if (count == 0) {
        assert(!minheap_min(binary) && !fibheap_min(fib));
        return;
    }
    int expected = entries[0].key;
    for (size_t i = 1; i < count; ++i) {
        if (entries[i].key < expected) {
            expected = entries[i].key;
        }
    }
    assert(minheap_key(minheap_min(binary)) == expected);
    assert(fibheap_key(fibheap_min(fib)) == expected);
}

static void test_mixed_operations(void)
{
    struct minheap *binary = minheap_create();
    struct fibheap *fib = NULL;
    struct entry entries[CAPACITY];
    size_t count = 0;
    assert(binary);

    for (size_t step = 0; step < 30000; ++step) {
        uint32_t operation = next_random() % 10;
        if (count == 0 || (operation < 5 && count < CAPACITY)) {
            int key = (int)(next_random() % 128) - 64;
            assert(minheap_insert(binary, key, NULL));
            fib = fibheap_insert_with_node(fib, key, NULL, &entries[count].node);
            assert(fib && entries[count].node);
            entries[count++].key = key;
        } else if (operation < 7) {
            size_t i = next_random() % count;
            int new_key = entries[i].key - (int)(next_random() % 32 + 1);
            assert(minheap_decrease_key(binary, entries[i].key, new_key));
            fib = fibheap_decrease_key(fib, entries[i].node, new_key);
            entries[i].key = new_key;
        } else if (operation == 7) {
            size_t i = next_random() % count;
            int key = entries[i].key;
            size_t matches = 0;
            for (size_t j = 0; j < count; ++j) {
                if (entries[j].key == key) {
                    ++matches;
                }
            }
            /* При уникальном ключе известно, какой дескриптор удалён. */
            if (matches == 1) {
                fib = fibheap_delete(fib, key);
                assert(minheap_delete(binary, key));
                --count;
                if (i < count) {
                    entries[i] = entries[count];
                }
            } else {
                assert(fibheap_delete(fib, ABSENT_KEY) == fib);
                assert(!minheap_delete(binary, ABSENT_KEY));
            }
        } else {
            size_t i = 0;
            while (i < count && entries[i].node != fibheap_min(fib)) {
                ++i;
            }
            assert(i < count);
            fib = fibheap_extractmin(fib);
            assert(minheap_extractmin(binary));
            --count;
            if (i < count) {
                entries[i] = entries[count];
            }
        }
        check_minimum(binary, fib, entries, count);
    }

    while (count != 0) {
        assert(minheap_key(minheap_min(binary)) == fibheap_key(fibheap_min(fib)));
        assert(minheap_extractmin(binary));
        fib = fibheap_extractmin(fib);
        --count;
    }
    assert(!fib && !minheap_min(binary));
    minheap_free(binary);
}

int main(void)
{
    test_binary_edges();
    test_fibonacci_edges();
    test_fibonacci_cascade();
    test_mixed_operations();
    puts("All heap tests passed.");
    return 0;
}

#include "minheap.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Каждая запись владеет копией строки; NULL также допустим. */
struct entry {
    int key;
    char *value;
};

/* Компактное представление полного двоичного дерева в массиве. */
struct minheap {
    struct entry *entries;
    size_t size;
    size_t capacity;
};

static char *copy_value(const char *value)
{
    size_t length;
    char *copy;

    if (!value)
        return NULL;
    length = strlen(value) + 1;
    copy = malloc(length);
    if (copy)
        memcpy(copy, value, length);
    return copy;
}

static void swap(struct entry *first, struct entry *second)
{
    struct entry temp = *first;
    *first = *second;
    *second = temp;
}

static void sift_up(struct minheap *heap, size_t index)
{
    while (index) {
        size_t parent = (index - 1) / 2;
        if (heap->entries[parent].key <= heap->entries[index].key)
            break;
        swap(&heap->entries[parent], &heap->entries[index]);
        index = parent;
    }
}

static void sift_down(struct minheap *heap, size_t index)
{
    while (index < heap->size / 2) {
        size_t child = index * 2 + 1;
        if (child + 1 < heap->size && heap->entries[child + 1].key < heap->entries[child].key)
            ++child;
        if (heap->entries[index].key <= heap->entries[child].key)
            break;
        swap(&heap->entries[index], &heap->entries[child]);
        index = child;
    }
}

struct minheap *minheap_create(void)
{
    return calloc(1, sizeof(struct minheap));
}

void minheap_free(struct minheap *heap)
{
    size_t index;
    if (!heap)
        return;
    for (index = 0; index < heap->size; ++index)
        free(heap->entries[index].value);
    free(heap->entries);
    free(heap);
}

struct minheap *minheap_insert(struct minheap *heap, int key, char *value)
{
    char *copy;
    struct entry *entries;
    size_t capacity;

    if (!heap)
        return NULL;
    copy = copy_value(value);
    if (value && !copy)
        return NULL;
    if (heap->size == heap->capacity) {
        capacity = heap->capacity ? heap->capacity * 2 : 16;
        if (capacity < heap->capacity || capacity > SIZE_MAX / sizeof *entries) {
            free(copy);
            return NULL;
        }
        entries = realloc(heap->entries, capacity * sizeof *entries);
        if (!entries) {
            free(copy);
            return NULL;
        }
        heap->entries = entries;
        heap->capacity = capacity;
    }
    heap->entries[heap->size].key = key;
    heap->entries[heap->size].value = copy;
    sift_up(heap, heap->size++);
    return heap;
}

struct minheap *minheap_min(struct minheap *heap)
{
    return heap && heap->size ? heap : NULL;
}

struct minheap *minheap_extractmin(struct minheap *heap)
{
    if (!heap || !heap->size)
        return NULL;
    free(heap->entries[0].value);
    --heap->size;
    if (heap->size) {
        heap->entries[0] = heap->entries[heap->size];
        sift_down(heap, 0);
    }
    return heap;
}

struct minheap *minheap_decrease_key(struct minheap *heap, int key, int newkey)
{
    size_t index;
    if (!heap || newkey > key)
        return NULL;
    for (index = 0; index < heap->size && heap->entries[index].key != key; ++index)
        ;
    if (index == heap->size)
        return NULL;
    heap->entries[index].key = newkey;
    sift_up(heap, index);
    return heap;
}

struct minheap *minheap_delete(struct minheap *heap, int key)
{
    size_t index;
    if (!heap)
        return NULL;
    for (index = 0; index < heap->size && heap->entries[index].key != key; ++index)
        ;
    if (index == heap->size)
        return NULL;
    /* Перемещаем выбранную запись в корень без фиктивного минимального ключа. */
    while (index) {
        size_t parent = (index - 1) / 2;
        swap(&heap->entries[index], &heap->entries[parent]);
        index = parent;
    }
    return minheap_extractmin(heap);
}

int minheap_key(const struct minheap *heap)
{
    return heap->entries[0].key;
}

const char *minheap_value(const struct minheap *heap)
{
    return heap->entries[0].value;
}

size_t minheap_size(const struct minheap *heap)
{
    return heap ? heap->size : 0;
}

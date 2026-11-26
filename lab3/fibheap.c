#include "fibheap.h"

#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* Узел входит в кольцо соседей; child указывает на одно из колец детей.
   Корень не имеет родителя, mark учитывает потерю ребёнка у некорня. */
struct fibheap {
    int key;
    int mark;
    size_t degree;
    char *value;
    struct fibheap *parent;
    struct fibheap *child;
    struct fibheap *left;
    struct fibheap *right;
};

static void singleton(struct fibheap *node)
{
    node->left = node;
    node->right = node;
}

/* После отсоединения node представляет собой самостоятельное кольцо. */
static void remove_ring(struct fibheap *node)
{
    node->left->right = node->right;
    node->right->left = node->left;
    singleton(node);
}

/* Склеиваем два непустых кольца, меняя только четыре ссылки. */
static void join(struct fibheap *first, struct fibheap *second)
{
    struct fibheap *first_next = first->right;
    struct fibheap *second_last = second->left;
    first->right = second;
    second->left = first;
    second_last->right = first_next;
    first_next->left = second_last;
}

struct fibheap *fibheap_union(struct fibheap *first, struct fibheap *second)
{
    if (!first)
        return second;
    if (!second)
        return first;
    join(first, second);
    return second->key < first->key ? second : first;
}

struct fibheap *fibheap_insert_with_node(struct fibheap *heap, int key, char *value,
                                         struct fibheap **out)
{
    struct fibheap *node;
    size_t length;
    if (out)
        *out = NULL;
    node = calloc(1, sizeof *node);
    if (!node)
        return NULL;
    if (value) {
        length = strlen(value) + 1;
        node->value = malloc(length);
        if (!node->value) {
            free(node);
            return NULL;
        }
        memcpy(node->value, value, length);
    }
    node->key = key;
    singleton(node);
    if (out)
        *out = node;
    return fibheap_union(heap, node);
}

struct fibheap *fibheap_insert(struct fibheap *heap, int key, char *value)
{
    return fibheap_insert_with_node(heap, key, value, NULL);
}

struct fibheap *fibheap_min(struct fibheap *heap)
{
    return heap;
}

int fibheap_key(const struct fibheap *node)
{
    return node->key;
}

const char *fibheap_value(const struct fibheap *node)
{
    return node->value;
}

/* child уже отсоединён от кольца корней. */
static void link_child(struct fibheap *parent, struct fibheap *child)
{
    child->parent = parent;
    child->mark = 0;
    if (parent->child)
        join(parent->child, child);
    else
        parent->child = child;
    ++parent->degree;
}

/* Дерево степени d содержит не менее F_(d+2) узлов; число узлов
   ограничено адресным пространством, поэтому этой таблицы достаточно. */
#define DEGREE_LIMIT (2 * sizeof(size_t) * CHAR_BIT + 2)

static struct fibheap *consolidate(struct fibheap *roots)
{
    struct fibheap *table[DEGREE_LIMIT] = {0};
    struct fibheap *node;
    struct fibheap *other;
    struct fibheap *temp;
    struct fibheap *minimum = NULL;
    size_t degree;
    size_t index;

    /* В каждой ячейке хранится не более одного отдельного дерева степени d.
       При совпадении степеней больший корень становится ребёнком меньшего. */
    while (roots) {
        node = roots;
        if (node->right == node) {
            roots = NULL;
        } else {
            roots = node->right;
            remove_ring(node);
        }
        degree = node->degree;
        while (table[degree]) {
            other = table[degree];
            table[degree] = NULL;
            if (other->key < node->key) {
                temp = node;
                node = other;
                other = temp;
            }
            link_child(node, other);
            degree = node->degree;
        }
        table[degree] = node;
    }
    for (index = 0; index < DEGREE_LIMIT; ++index) {
        node = table[index];
        if (!node)
            continue;
        /* Все корни таблицы по-прежнему являются отдельными кольцами. */
        if (!minimum) {
            minimum = node;
        } else {
            join(minimum, node);
            if (node->key < minimum->key)
                minimum = node;
        }
    }
    return minimum;
}

/* Удаляет любой корень: delete использует это без фиктивного ключа -INF. */
static struct fibheap *remove_root(struct fibheap *root)
{
    struct fibheap *roots;
    struct fibheap *children;
    struct fibheap *node;
    if (root->child) {
        children = root->child;
        node = children;
        do {
            node->parent = NULL;
            node->mark = 0;
            node = node->right;
        } while (node != children);
        join(root, children);
    }
    roots = root->right == root ? NULL : root->right;
    remove_ring(root);
    free(root->value);
    free(root);
    return roots ? consolidate(roots) : NULL;
}

struct fibheap *fibheap_extractmin(struct fibheap *heap)
{
    return heap ? remove_root(heap) : NULL;
}

/* Переносим ребёнка в кольцо корней и исправляем степень родителя. */
static struct fibheap *cut(struct fibheap *heap, struct fibheap *node,
                           struct fibheap *parent)
{
    if (node->right == node) {
        parent->child = NULL;
    } else {
        if (parent->child == node)
            parent->child = node->right;
        remove_ring(node);
    }
    --parent->degree;
    node->parent = NULL;
    node->mark = 0;
    join(heap, node);
    return node->key < heap->key ? node : heap;
}

/* Первая потеря ребёнка помечает узел, вторая отсекает его от родителя. */
static struct fibheap *cascade(struct fibheap *heap, struct fibheap *node)
{
    struct fibheap *parent;
    while ((parent = node->parent) != NULL) {
        if (!node->mark) {
            node->mark = 1;
            break;
        }
        heap = cut(heap, node, parent);
        node = parent;
    }
    return heap;
}

struct fibheap *fibheap_decrease_key(struct fibheap *heap, struct fibheap *node,
                                     int newkey)
{
    struct fibheap *parent;
    if (!heap || !node || newkey > node->key)
        return heap;
    node->key = newkey;
    parent = node->parent;
    if (parent && node->key < parent->key) {
        heap = cut(heap, node, parent);
        heap = cascade(heap, parent);
    }
    return node->key < heap->key ? node : heap;
}

/* Итеративный обход кольцевых списков через указатели на родителей. */
static struct fibheap *find_key(struct fibheap *root, int key)
{
    struct fibheap *node = root;
    if (!root)
        return NULL;
    for (;;) {
        if (node->key == key)
            return node;
        if (node->child) {
            node = node->child;
            continue;
        }
        while (node->right == (node->parent ? node->parent->child : root)) {
            if (!node->parent)
                return NULL;
            node = node->parent;
        }
        node = node->right;
    }
}

struct fibheap *fibheap_delete(struct fibheap *heap, int key)
{
    struct fibheap *node = find_key(heap, key);
    struct fibheap *parent;
    if (!node)
        return heap;
    parent = node->parent;
    if (parent) {
        heap = cut(heap, node, parent);
        heap = cascade(heap, parent);
    }
    return remove_root(node);
}

void fibheap_free(struct fibheap *heap)
{
    struct fibheap *next;
    /* Разворачиваем детей в список корней без дополнительного стека. */
    while (heap) {
        if (heap->child)
            join(heap, heap->child);
        next = heap->right == heap ? NULL : heap->right;
        remove_ring(heap);
        free(heap->value);
        free(heap);
        heap = next;
    }
}

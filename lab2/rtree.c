#include "rtree.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Собственная копия метки: дерево не зависит от времени жизни ключа. */
static char *copy_part(const char *s, size_t n)
{
    char *p = malloc(n + 1);
    if (p) { memcpy(p, s, n); p[n] = '\0'; }
    return p;
}

static struct rtree *new_node(const char *s, size_t n, int terminal, uint32_t value)
{
    struct rtree *node = calloc(1, sizeof(*node));
    if (!node) return NULL;
    node->label = copy_part(s, n);
    if (!node->label) { free(node); return NULL; }
    node->terminal = terminal;
    node->value = value;
    return node;
}

struct rtree *rtree_create(void) { return new_node("", 0, 0, 0); }

/* Общая часть двух строк определяет место разветвления. */
static size_t common_prefix(const char *a, const char *b)
{
    size_t n = 0;
    while (a[n] && b[n] && a[n] == b[n]) ++n;
    return n;
}

struct rtree *rtree_insert(struct rtree *root, const char *key, uint32_t value)
{
    struct rtree *parent = root, *node;
    const char *rest = key;
    if (!root || !key) return NULL;
    while (*rest) {
        /* Среди детей может быть только одна метка с таким первым байтом. */
        for (node = parent->child; node && node->label[0] != *rest; node = node->next) {}
        if (!node) {
            node = new_node(rest, strlen(rest), 1, value);
            if (!node) return NULL;
            node->next = parent->child;
            parent->child = node;
            return root;
        }
        {
            size_t n = common_prefix(node->label, rest);
            if (node->label[n] == '\0') {
                rest += n;
                parent = node;
                continue;
            }
            /* Делим старое ребро. Сначала выделяем всю память: при ошибке
               исходное дерево останется нетронутым. */
            char *prefix = copy_part(node->label, n);
            char *suffix = copy_part(node->label + n, strlen(node->label + n));
            struct rtree *old = calloc(1, sizeof(*old));
            struct rtree *added = NULL;
            if (rest[n]) added = new_node(rest + n, strlen(rest + n), 1, value);
            if (!prefix || !suffix || !old || (rest[n] && !added)) {
                free(prefix); free(suffix); free(old);
                if (added) { free(added->label); free(added); }
                return NULL;
            }
            old->label = suffix;
            old->terminal = node->terminal; old->value = node->value;
            old->child = node->child;
            old->next = added;
            free(node->label);
            node->label = prefix;
            node->terminal = !rest[n]; node->value = value;
            node->child = old;
            return root;
        }
    }
    /* Пустой ключ хранится в корне; повторная вставка обновляет значение. */
    parent->terminal = 1; parent->value = value;
    return root;
}

struct rtree *rtree_lookup(struct rtree *root, const char *key)
{
    struct rtree *node = root;
    if (!node || !key) return NULL;
    while (*key) {
        struct rtree *child;
        size_t n;
        for (child = node->child; child && child->label[0] != *key; child = child->next) {}
        if (!child) return NULL;
        n = strlen(child->label);
        /* strncmp безопасно останавливается на нулевом байте ключа. */
        if (strncmp(child->label, key, n) != 0) return NULL;
        key += n; node = child;
    }
    return node->terminal ? node : NULL;
}

/* Удаление снизу вверх: убираем пустые листья и склеиваем одиночные рёбра. */
static int delete_from(struct rtree *node, const char *key)
{
    struct rtree **link, *child;
    size_t n;
    if (!*key) {
        if (!node->terminal) return 0;
        node->terminal = 0;
        return 1;
    }
    link = &node->child;
    while (*link && (*link)->label[0] != *key) link = &(*link)->next;
    child = *link;
    if (!child) return 0;
    n = strlen(child->label);
    if (strncmp(child->label, key, n) != 0 || !delete_from(child, key + n)) return 0;
    if (!child->terminal && !child->child) {
        *link = child->next;
        free(child->label); free(child);
    } else if (!child->terminal && child->child && !child->child->next) {
        struct rtree *only = child->child;
        size_t a = strlen(child->label), b = strlen(only->label);
        char *joined = malloc(a + b + 1);
        /* При нехватке памяти дерево остаётся корректным, но это ребро
           временно не сжато. Поиск и последующие операции продолжают работать. */
        if (joined) {
            memcpy(joined, child->label, a);
            memcpy(joined + a, only->label, b + 1);
            free(child->label); child->label = joined;
            child->terminal = only->terminal; child->value = only->value;
            child->child = only->child;
            free(only->label); free(only);
        }
    }
    return 1;
}

struct rtree *rtree_delete(struct rtree *root, const char *key)
{
    if (root && key) (void)delete_from(root, key);
    return root;
}

void rtree_print(struct rtree *root, int level)
{
    struct rtree *child;
    int i;
    if (!root) return;
    for (i = 0; i < level; ++i) printf("  ");
    printf("%s", *root->label ? root->label : "(root)");
    if (root->terminal) printf(" = %u", (unsigned)root->value);
    putchar('\n');
    for (child = root->child; child; child = child->next) rtree_print(child, level + 1);
}

void rtree_free(struct rtree *root)
{
    struct rtree *child, *next;
    if (!root) return;
    for (child = root->child; child; child = next) {
        next = child->next;
        rtree_free(child);
    }
    free(root->label); free(root);
}

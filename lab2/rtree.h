#ifndef RTREE_H
#define RTREE_H
#include <stdint.h>

/* Метка ребра от родителя; корень имеет пустую метку. */
struct rtree {
    char *label;
    uint32_t value;
    int terminal;                 /* здесь заканчивается сохранённый ключ */
    struct rtree *child, *next;   /* первый потомок и следующий сосед */
};

struct rtree *rtree_create(void);
/* Возвращает root при успехе, NULL при ошибке; дерево при ошибке не меняется. */
struct rtree *rtree_insert(struct rtree *root, const char *key, uint32_t value);
struct rtree *rtree_lookup(struct rtree *root, const char *key);
/* Возвращает root; отсутствие ключа не является ошибкой. */
struct rtree *rtree_delete(struct rtree *root, const char *key);
void rtree_print(struct rtree *root, int level);
void rtree_free(struct rtree *root);
#endif

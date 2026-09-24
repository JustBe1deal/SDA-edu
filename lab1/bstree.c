/*
 * Обычное (несбалансированное) бинарное дерево поиска (BST).
 *
 * В отличие от rbtree.c здесь нет цвета узлов и нет никакой
 * балансировки: как элементы вставили, такая форма у дерева и
 * получится. Для случайных ключей дерево получается "почти
 * сбалансированным" (высота ~ O(log n)), а если вставлять ключи
 * по возрастанию -- дерево вырождается в связный список (высота
 * O(n)). Это и есть тот самый "худший случай" из лабораторной.
 *
 * Интерфейс специально идентичен rbtree.h, чтобы одинаковым кодом
 * замерять время для обоих деревьев.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct bstree {
    int key;
    char *value;
    struct bstree *left;
    struct bstree *right;
};

#include "bstree.h"

static struct bstree *new_node(int key, char *value)
{
    struct bstree *n = malloc(sizeof(*n));
    if (!n) {
        fprintf(stderr, "bstree: out of memory\n");
        exit(EXIT_FAILURE);
    }
    n->key = key;
    n->value = value ? strdup(value) : NULL;
    n->left = n->right = NULL;
    return n;
}

/* Вставка -- обычный спуск по правилу BST:
 * ключ меньше -- налево, ключ больше -- направо, ключ равен -- на
 * это место (обновляем значение). Никакой балансировки нет. */
struct bstree *bstree_add(struct bstree *root, int key, char *value)
{
    struct bstree *parent = NULL;
    struct bstree *cur = root;
    struct bstree *z;

    while (cur) {
        parent = cur;
        if (key == cur->key) {
            free(cur->value);
            cur->value = value ? strdup(value) : NULL;
            return root;
        } else if (key < cur->key) {
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }

    z = new_node(key, value);
    if (!parent)
        return z;               /* дерево было пустым */
    else if (key < parent->key)
        parent->left = z;
    else
        parent->right = z;

    return root;
}

struct bstree *bstree_lookup(struct bstree *root, int key)
{
    while (root && key != root->key)
        root = (key < root->key) ? root->left : root->right;
    return root;
}

struct bstree *bstree_min(struct bstree *root)
{
    if (!root)
        return NULL;
    while (root->left)
        root = root->left;
    return root;
}

struct bstree *bstree_max(struct bstree *root)
{
    if (!root)
        return NULL;
    while (root->right)
        root = root->right;
    return root;
}

/*
 * Удаление узла с ключом key. Классические три случая учебника:
 *   1. нет детей          -- просто убираем узел;
 *   2. один ребенок       -- ребенок занимает место узла;
 *   3. два ребенка        -- ищем преемника (минимум правого
 *                             поддерева), переносим его ключ/значение
 *                             на место удаляемого узла, а сам
 *                             преемник (у него не более одного,
 *                             правого, ребенка) удаляем по случаю 1/2.
 *
 * Указателей на родителя в узле нет, поэтому при спуске вручную
 * запоминаем родителя в переменной parent, чтобы потом перелинковать
 * его left/right.
 */
struct bstree *bstree_delete(struct bstree *root, int key)
{
    struct bstree *parent = NULL;
    struct bstree *node = root;
    struct bstree *child;

    /* 1. Ищем удаляемый узел, попутно запоминая его родителя. */
    while (node && node->key != key) {
        parent = node;
        node = (key < node->key) ? node->left : node->right;
    }
    if (!node)
        return root; /* ключа нет -- удалять нечего */

    /* 2. Если у узла два ребенка -- сводим задачу к удалению узла
     *    максимум с одним ребенком: находим преемника (min правого
     *    поддерева) и подменяем ключ/значение, а "настоящее" удаление
     *    будем делать для преемника. */
    if (node->left && node->right) {
        struct bstree *succ_parent = node;
        struct bstree *succ = node->right;

        while (succ->left) {
            succ_parent = succ;
            succ = succ->left;
        }

        free(node->value);
        node->key = succ->key;
        node->value = succ->value ? strdup(succ->value) : NULL;

        free(succ->value);
        succ->value = NULL; /* чтобы не освободить дважды ниже */

        parent = succ_parent;
        node = succ; /* теперь удаляем узел succ, у него нет левого ребенка */
    }

    /* 3. У node теперь не более одного ребенка -- подвешиваем этого
     *    единственного ребенка (или NULL) на место node в родителе. */
    child = node->left ? node->left : node->right;

    if (!parent)
        root = child;                      /* удаляли корень */
    else if (parent->left == node)
        parent->left = child;
    else
        parent->right = child;

    free(node->value);
    free(node);

    return root;
}

/*
 * Освобождение сделано нерекурсивным: в худшем случае (вставка по
 * возрастанию) bstree вырождается в цепочку из n узлов, и рекурсивный
 * обход такой глубины переполнил бы стек уже на n порядка нескольких
 * десятков тысяч. Явный стек в куче не ограничен размером стека потока.
 */
void bstree_free(struct bstree *root)
{
    size_t cap = 64, top = 0;
    struct bstree **stack;

    if (!root)
        return;

    stack = malloc(cap * sizeof(*stack));
    if (!stack) {
        fprintf(stderr, "bstree_free: out of memory\n");
        exit(EXIT_FAILURE);
    }
    stack[top++] = root;

    while (top > 0) {
        struct bstree *n = stack[--top];

        if (n->left) {
            if (top == cap) {
                cap *= 2;
                stack = realloc(stack, cap * sizeof(*stack));
            }
            stack[top++] = n->left;
        }
        if (n->right) {
            if (top == cap) {
                cap *= 2;
                stack = realloc(stack, cap * sizeof(*stack));
            }
            stack[top++] = n->right;
        }
        free(n->value);
        free(n);
    }
    free(stack);
}

void bstree_print_dfs(struct bstree *root, int level)
{
    int i;

    if (!root)
        return;

    bstree_print_dfs(root->right, level + 1);

    for (i = 0; i < level; i++)
        printf("    ");
    printf("%d(%s)\n", root->key, root->value ? root->value : "");

    bstree_print_dfs(root->left, level + 1);
}

#ifdef BSTREE_MAIN
int main(void)
{
    struct bstree *root = NULL;
    int keys[] = { 10, 20, 30, 15, 5, 25, 1, 100, 50, 40 };
    size_t i, n = sizeof(keys) / sizeof(keys[0]);
    struct bstree *found;

    for (i = 0; i < n; i++) {
        char buf[16];
        snprintf(buf, sizeof(buf), "v%d", keys[i]);
        root = bstree_add(root, keys[i], buf);
    }

    printf("Дерево после вставки (случайный порядок):\n");
    bstree_print_dfs(root, 0);

    found = bstree_lookup(root, 25);
    printf("\nПоиск key=25: %s\n", found ? found->value : "не найдено");
    printf("min = %d, max = %d\n",
           bstree_min(root)->key, bstree_max(root)->key);

    printf("\nУдаляем 20 и 10:\n");
    root = bstree_delete(root, 20);
    root = bstree_delete(root, 10);
    bstree_print_dfs(root, 0);
    bstree_free(root);

    /* Демонстрация худшего случая: вставка по возрастанию. */
    root = NULL;
    for (i = 1; i <= 8; i++)
        root = bstree_add(root, (int)i, NULL);
    printf("\nХудший случай (вставка 1..8 по возрастанию) -- дерево-цепочка:\n");
    bstree_print_dfs(root, 0);
    bstree_free(root);

    return 0;
}
#endif

/*
 * Красно-черное дерево (Red-Black Tree).
 *
 * Инварианты дерева (то, что мы обязаны сохранять после каждой вставки
 * и удаления):
 *   1. Каждый узел либо КРАСНЫЙ, либо ЧЕРНЫЙ.
 *   2. Корень всегда ЧЕРНЫЙ.
 *   3. "Пустые" листья (NULL-указатели) считаются ЧЕРНЫМИ.
 *   4. У красного узла оба потомка черные (нет двух красных подряд).
 *   5. От данного узла до любого листа в его поддереве проходит
 *      одинаковое число черных узлов (black-height).
 *
 * Из инварианта 5 (в паре с инвариантом 4, который запрещает длинные
 * "красные цепочки") следует, что высота дерева не превышает
 * 2*log2(n+1) -- то есть дерево гарантированно сбалансировано,
 * и все операции работают за O(log n).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { RB_RED, RB_BLACK } rbcolor;

struct rbtree {
    int key;
    char *value;
    rbcolor color;
    struct rbtree *left;
    struct rbtree *right;
    struct rbtree *parent;
};

#include "rbtree.h"

/* NULL трактуем как черный лист -- удобно, чтобы не заводить
 * отдельный sentinel-узел и не усложнять код указателями на него. */
static int is_red(struct rbtree *n)
{
    return n != NULL && n->color == RB_RED;
}

static struct rbtree *new_node(int key, char *value, rbcolor color,
                                struct rbtree *parent)
{
    struct rbtree *n = malloc(sizeof(*n));
    if (!n) {
        fprintf(stderr, "rbtree: out of memory\n");
        exit(EXIT_FAILURE);
    }
    n->key = key;
    n->value = value ? strdup(value) : NULL;
    n->color = color;
    n->left = n->right = NULL;
    n->parent = parent;
    return n;
}

/*
 * Левый малый поворот вокруг x:
 *
 *      x                 y
 *     / \               / \
 *    a   y     -->     x   c
 *       / \           / \
 *      b   c         a   b
 *
 * Ключевое свойство BST (a < x < b < y < c) сохраняется, меняется
 * только "форма" дерева -- это и используется, чтобы после вставки
 * или удаления вернуть дереву сбалансированный вид.
 */
static void rotate_left(struct rbtree **root, struct rbtree *x)
{
    struct rbtree *y = x->right;

    x->right = y->left;
    if (y->left)
        y->left->parent = x;

    y->parent = x->parent;
    if (!x->parent)
        *root = y;
    else if (x == x->parent->left)
        x->parent->left = y;
    else
        x->parent->right = y;

    y->left = x;
    x->parent = y;
}

/* Зеркальный вариант rotate_left. */
static void rotate_right(struct rbtree **root, struct rbtree *x)
{
    struct rbtree *y = x->left;

    x->left = y->right;
    if (y->right)
        y->right->parent = x;

    y->parent = x->parent;
    if (!x->parent)
        *root = y;
    else if (x == x->parent->right)
        x->parent->right = y;
    else
        x->parent->left = y;

    y->right = x;
    x->parent = y;
}

/* ------------------------------------------------------------------ */
/* Добавление                                                         */
/* ------------------------------------------------------------------ */

/*
 * После обычной BST-вставки новый узел красим в КРАСНЫЙ (это не меняет
 * black-height ни для одного пути -- инвариант 5 не ломается) и чиним
 * единственную проблему, которая могла возникнуть: два красных узла
 * подряд (нарушение инварианта 4), если родитель тоже красный.
 *
 * z -- вставленный узел, всегда красный. Поднимаемся вверх, пока
 * родитель z красный.
 */
static void insert_fixup(struct rbtree **root, struct rbtree *z)
{
    while (is_red(z->parent)) {
        struct rbtree *g = z->parent->parent; /* дед z, всегда существует,
                                                  т.к. родитель красный,
                                                  а корень всегда черный */
        if (z->parent == g->left) {
            struct rbtree *u = g->right; /* дядя */

            if (is_red(u)) {
                /* Случай 1: дядя красный.
                 * Перекрашиваем родителя и дядю в черный, деда -- в
                 * красный, и продолжаем проверку уже от деда: проблема
                 * "переехала" на два уровня вверх. */
                z->parent->color = RB_BLACK;
                u->color = RB_BLACK;
                g->color = RB_RED;
                z = g;
            } else {
                if (z == z->parent->right) {
                    /* Случай 2: z -- правый потомок, дядя черный.
                     * Поворотом влево сводим к случаю 3. */
                    z = z->parent;
                    rotate_left(root, z);
                }
                /* Случай 3: z -- левый потомок, дядя черный.
                 * Один поворот вправо вокруг деда восстанавливает все
                 * инварианты. */
                z->parent->color = RB_BLACK;
                g->color = RB_RED;
                rotate_right(root, g);
            }
        } else {
            /* Полностью симметричные случаи для правой ветки. */
            struct rbtree *u = g->left;

            if (is_red(u)) {
                z->parent->color = RB_BLACK;
                u->color = RB_BLACK;
                g->color = RB_RED;
                z = g;
            } else {
                if (z == z->parent->left) {
                    z = z->parent;
                    rotate_right(root, z);
                }
                z->parent->color = RB_BLACK;
                g->color = RB_RED;
                rotate_left(root, g);
            }
        }
    }
    (*root)->color = RB_BLACK; /* инвариант 2 */
}

struct rbtree *rbtree_add(struct rbtree *root, int key, char *value)
{
    struct rbtree *parent = NULL;
    struct rbtree *cur = root;
    struct rbtree *z;

    /* Обычный поиск места вставки, как в BST. */
    while (cur) {
        parent = cur;
        if (key == cur->key) {
            /* Ключ уже есть -- просто обновляем значение. */
            free(cur->value);
            cur->value = value ? strdup(value) : NULL;
            return root;
        } else if (key < cur->key) {
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }

    z = new_node(key, value, RB_RED, parent);
    if (!parent)
        root = z;
    else if (key < parent->key)
        parent->left = z;
    else
        parent->right = z;

    insert_fixup(&root, z);
    return root;
}

/* ------------------------------------------------------------------ */
/* Поиск, минимум, максимум -- как в обычном BST, балансировка         */
/* красно-черного дерева тут вообще не используется, только строгая    */
/* гарантия его высоты O(log n) делает эти операции быстрыми.          */
/* ------------------------------------------------------------------ */

struct rbtree *rbtree_lookup(struct rbtree *root, int key)
{
    while (root && key != root->key)
        root = (key < root->key) ? root->left : root->right;
    return root;
}

struct rbtree *rbtree_min(struct rbtree *root)
{
    if (!root)
        return NULL;
    while (root->left)
        root = root->left;
    return root;
}

struct rbtree *rbtree_max(struct rbtree *root)
{
    if (!root)
        return NULL;
    while (root->right)
        root = root->right;
    return root;
}

/* ------------------------------------------------------------------ */
/* Удаление                                                            */
/* ------------------------------------------------------------------ */

/* Заменяет поддерево с корнем u на поддерево с корнем v в родителе u.
 * v может быть NULL. */
static void transplant(struct rbtree **root, struct rbtree *u,
                        struct rbtree *v)
{
    if (!u->parent)
        *root = v;
    else if (u == u->parent->left)
        u->parent->left = v;
    else
        u->parent->right = v;

    if (v)
        v->parent = u->parent;
}

/*
 * Чиним дерево после удаления черного узла: x -- узел, который занял
 * место удаленного (может быть NULL -- "черный NULL-лист"), поэтому
 * его родителя передаем отдельным параметром x_parent (у NULL нет
 * своего ->parent).
 *
 * Идея: x несет "лишний" черный цвет (double black), из-за которого
 * все пути через x на один черный узел короче путей через брата x.
 * Мы либо сдвигаем эту лишнюю черноту вверх по дереву, либо поворотами
 * и перекраской устраняем ее за один шаг.
 */
static void delete_fixup(struct rbtree **root, struct rbtree *x,
                          struct rbtree *x_parent)
{
    while (x != *root && !is_red(x)) {
        if (x == x_parent->left) {
            struct rbtree *w = x_parent->right; /* брат x */

            if (is_red(w)) {
                /* Случай 1: брат красный -- перекрашиваем и поворачиваем,
                 * чтобы свести к одному из случаев 2-4, где брат черный. */
                w->color = RB_BLACK;
                x_parent->color = RB_RED;
                rotate_left(root, x_parent);
                w = x_parent->right;
            }

            if (!is_red(w->left) && !is_red(w->right)) {
                /* Случай 2: брат черный, оба его потомка черные.
                 * Забираем один черный уровень у брата (красим его в
                 * красный) и переносим "лишнюю черноту" на родителя. */
                w->color = RB_RED;
                x = x_parent;
                x_parent = x->parent;
            } else {
                if (!is_red(w->right)) {
                    /* Случай 3: у брата красный только левый потомок.
                     * Поворотом сводим к случаю 4. */
                    if (w->left)
                        w->left->color = RB_BLACK;
                    w->color = RB_RED;
                    rotate_right(root, w);
                    w = x_parent->right;
                }
                /* Случай 4: у брата красный правый потомок.
                 * Один поворот вокруг родителя убирает лишнюю черноту
                 * полностью -- цикл завершится. */
                w->color = x_parent->color;
                x_parent->color = RB_BLACK;
                if (w->right)
                    w->right->color = RB_BLACK;
                rotate_left(root, x_parent);
                x = *root;
                x_parent = NULL;
            }
        } else {
            /* Симметричные случаи для правой ветки. */
            struct rbtree *w = x_parent->left;

            if (is_red(w)) {
                w->color = RB_BLACK;
                x_parent->color = RB_RED;
                rotate_right(root, x_parent);
                w = x_parent->left;
            }

            if (!is_red(w->right) && !is_red(w->left)) {
                w->color = RB_RED;
                x = x_parent;
                x_parent = x->parent;
            } else {
                if (!is_red(w->left)) {
                    if (w->right)
                        w->right->color = RB_BLACK;
                    w->color = RB_RED;
                    rotate_left(root, w);
                    w = x_parent->left;
                }
                w->color = x_parent->color;
                x_parent->color = RB_BLACK;
                if (w->left)
                    w->left->color = RB_BLACK;
                rotate_right(root, x_parent);
                x = *root;
                x_parent = NULL;
            }
        }
    }
    if (x)
        x->color = RB_BLACK; /* убираем лишнюю черноту / чиним случай,
                                 когда x стал красным -- просто красим
                                 его в черный, что компенсирует нехватку */
}

struct rbtree *rbtree_delete(struct rbtree *root, int key)
{
    struct rbtree *z = rbtree_lookup(root, key);
    struct rbtree *y, *x, *x_parent;
    rbcolor y_original_color;

    if (!z)
        return root; /* ключа нет -- удалять нечего */

    y = z;
    y_original_color = y->color;

    if (!z->left) {
        /* Нет левого потомка: просто "поднимаем" правое поддерево. */
        x = z->right;
        x_parent = z->parent;
        transplant(&root, z, z->right);
    } else if (!z->right) {
        /* Нет правого потомка: аналогично поднимаем левое. */
        x = z->left;
        x_parent = z->parent;
        transplant(&root, z, z->left);
    } else {
        /* Оба потомка есть: находим преемника y (минимум правого
         * поддерева -- у него точно нет левого потомка) и ставим его
         * на место z, физически удаляя фактически y. */
        y = rbtree_min(z->right);
        y_original_color = y->color;
        x = y->right;

        if (y->parent == z) {
            x_parent = y;
        } else {
            x_parent = y->parent;
            transplant(&root, y, y->right);
            y->right = z->right;
            y->right->parent = y;
        }

        transplant(&root, z, y);
        y->left = z->left;
        y->left->parent = y;
        y->color = z->color;
    }

    free(z->value);
    free(z);

    /* Если физически удаленный узел (y) был черным, black-height для
     * части путей уменьшился -- нужна балансировка. Если он был
     * красным, ни один инвариант не нарушен, фиксап не требуется. */
    if (y_original_color == RB_BLACK)
        delete_fixup(&root, x, x_parent);

    return root;
}

void rbtree_free(struct rbtree *root)
{
    if (!root)
        return;
    rbtree_free(root->left);
    rbtree_free(root->right);
    free(root->value);
    free(root);
}

/* Печатает дерево "на боку": корень слева, у детей отступ больше.
 * Обходим сначала правое поддерево, потом текущий узел, потом левое --
 * так при повороте текста на 90 градусов получается привычная картинка
 * дерева, растущего вниз. */
void rbtree_print_dfs(struct rbtree *root, int level)
{
    int i;

    if (!root)
        return;

    rbtree_print_dfs(root->right, level + 1);

    for (i = 0; i < level; i++)
        printf("    ");
    printf("%d(%s)[%s]\n", root->key, root->value ? root->value : "",
           root->color == RB_RED ? "R" : "B");

    rbtree_print_dfs(root->left, level + 1);
}

/* ------------------------------------------------------------------ */
/* Небольшая демонстрация работы                                       */
/* ------------------------------------------------------------------ */

#ifdef RBTREE_MAIN
int main(void)
{
    struct rbtree *root = NULL;
    int keys[] = { 10, 20, 30, 15, 5, 25, 1, 100, 50, 40 };
    size_t i, n = sizeof(keys) / sizeof(keys[0]);
    struct rbtree *found;

    for (i = 0; i < n; i++) {
        char buf[16];
        snprintf(buf, sizeof(buf), "v%d", keys[i]);
        root = rbtree_add(root, keys[i], buf);
    }

    printf("Дерево после вставки:\n");
    rbtree_print_dfs(root, 0);

    found = rbtree_lookup(root, 25);
    printf("\nПоиск key=25: %s\n", found ? found->value : "не найдено");

    printf("min = %d, max = %d\n",
           rbtree_min(root)->key, rbtree_max(root)->key);

    printf("\nУдаляем 20 и 10:\n");
    root = rbtree_delete(root, 20);
    root = rbtree_delete(root, 10);
    rbtree_print_dfs(root, 0);

    rbtree_free(root);
    return 0;
}
#endif

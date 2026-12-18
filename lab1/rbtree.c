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

/* NULL считается чёрным листом. */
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

static void insert_fixup(struct rbtree **root, struct rbtree *z)
{
    while (is_red(z->parent)) {
        struct rbtree *g = z->parent->parent;
        if (z->parent == g->left) {
            struct rbtree *u = g->right;

            if (is_red(u)) {
                /* Красный дядя позволяет обойтись перекраской на этом уровне. */
                z->parent->color = RB_BLACK;
                u->color = RB_BLACK;
                g->color = RB_RED;
                z = g;
            } else {
                if (z == z->parent->right) {
                    z = z->parent;
                    rotate_left(root, z);
                }

                z->parent->color = RB_BLACK;
                g->color = RB_RED;
                rotate_right(root, g);
            }
        } else {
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
    (*root)->color = RB_BLACK;
}

struct rbtree *rbtree_add(struct rbtree *root, int key, char *value)
{
    struct rbtree *parent = NULL;
    struct rbtree *cur = root;
    struct rbtree *z;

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

/* После удаления чёрного узла путям через x не хватает одного чёрного узла.
   Родителя передаём отдельно, поскольку x может быть NULL. */
static void delete_fixup(struct rbtree **root, struct rbtree *x,
                          struct rbtree *x_parent)
{
    while (x != *root && !is_red(x)) {
        if (x == x_parent->left) {
            struct rbtree *w = x_parent->right;

            if (is_red(w)) {
                w->color = RB_BLACK;
                x_parent->color = RB_RED;
                rotate_left(root, x_parent);
                w = x_parent->right;
            }

            if (!is_red(w->left) && !is_red(w->right)) {
                /* Переносим дефицит чёрного цвета на уровень выше. */
                w->color = RB_RED;
                x = x_parent;
                x_parent = x->parent;
            } else {
                if (!is_red(w->right)) {
                    /* Поворот делает дальнего потомка брата красным. */
                    if (w->left)
                        w->left->color = RB_BLACK;
                    w->color = RB_RED;
                    rotate_right(root, w);
                    w = x_parent->right;
                }

                w->color = x_parent->color;
                x_parent->color = RB_BLACK;
                if (w->right)
                    w->right->color = RB_BLACK;
                rotate_left(root, x_parent);
                x = *root;
                x_parent = NULL;
            }
        } else {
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
        x->color = RB_BLACK;
}

struct rbtree *rbtree_delete(struct rbtree *root, int key)
{
    struct rbtree *z = rbtree_lookup(root, key);
    struct rbtree *y, *x, *x_parent;
    rbcolor y_original_color;

    if (!z)
        return root;

    y = z;
    y_original_color = y->color;

    if (!z->left) {
        x = z->right;
        x_parent = z->parent;
        transplant(&root, z, z->right);
    } else if (!z->right) {
        x = z->left;
        x_parent = z->parent;
        transplant(&root, z, z->left);
    } else {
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

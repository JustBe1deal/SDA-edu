#ifndef BSTREE_H
#define BSTREE_H

struct bstree *bstree_add(struct bstree *root, int key, char *value);
struct bstree *bstree_lookup(struct bstree *root, int key);
struct bstree *bstree_delete(struct bstree *root, int key);
struct bstree *bstree_min(struct bstree *root);
struct bstree *bstree_max(struct bstree *root);
void bstree_free(struct bstree *root);
void bstree_print_dfs(struct bstree *root, int level);

#endif /* BSTREE_H */

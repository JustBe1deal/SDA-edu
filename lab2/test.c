#include "rtree.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void check(struct rtree *root, const char *key, uint32_t value)
{
    struct rtree *n = rtree_lookup(root, key);
    assert(n && n->value == value);
}
int main(void)
{
    struct rtree *r = rtree_create();
    assert(r);
    assert(rtree_insert(r, "foobar", 1));
    assert(rtree_insert(r, "foo", 2));       /* новый ключ — префикс */
    assert(rtree_insert(r, "food", 3));      /* расхождение внутри ребра */
    assert(rtree_insert(r, "fo", 4));
    assert(rtree_insert(r, "", 5));
    assert(rtree_insert(r, "foo", 6));       /* обновление */
    check(r, "foobar", 1); check(r, "foo", 6); check(r, "food", 3); check(r, "fo", 4); check(r, "", 5);
    assert(!rtree_lookup(r, "f")); assert(!rtree_lookup(r, "foob")); assert(!rtree_lookup(r, "fool"));
    rtree_delete(r, "foo"); assert(!rtree_lookup(r, "foo")); check(r, "foobar", 1); check(r, "food", 3);
    rtree_delete(r, "food"); assert(!rtree_lookup(r, "food")); check(r, "foobar", 1);
    rtree_delete(r, "absent"); rtree_delete(r, ""); rtree_delete(r, "fo");
    check(r, "foobar", 1); assert(!strcmp(r->child->label, "foobar"));
    rtree_delete(r, "foobar"); assert(!r->child && !r->terminal);
    assert(!rtree_insert(r, NULL, 1)); assert(!rtree_lookup(r, NULL));
    rtree_free(r);
    puts("All tests passed.");
    return 0;
}

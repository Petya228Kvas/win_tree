#include "wintree.h"
#include <stdlib.h>

void wintree_rebuild(struct wintree *wt, const int *keys, struct op_stats *st)
{
    int n;
    int i;
    int p;
    uint64_t cmp = 0;
    uint64_t rd = 0;
    uint64_t wr = 0;

    if (wt == NULL || keys == NULL)
        return;

    n = wt->n;
    for (i = 0; i < n; i++)
        wt->keys[i] = keys[i];
    wr += (uint64_t)n;

    wt->tree[0] = 0;

    /* Построение дерева турниров снизу вверх ровно за (n - 1) сравнений */
    for (p = n - 1; p >= 1; p--) {
        int left = 2 * p;
        int right = left + 1;
        int idx_l;
        int idx_r;
        int key_l;
        int key_r;

        if (left >= n) {
            idx_l = left - n;
        } else {
            idx_l = wt->tree[left];
            rd++;
        }

        if (right >= n) {
            idx_r = right - n;
        } else {
            idx_r = wt->tree[right];
            rd++;
        }

        key_l = wt->keys[idx_l];
        key_r = wt->keys[idx_r];
        rd += 2;

        cmp++;
        wt->tree[p] = (key_l <= key_r) ? idx_l : idx_r;
        wr++;
    }

    if (st != NULL) {
        st->comparisons += cmp;
        st->mem_reads += rd;
        st->mem_writes += wr;
    }
}

struct wintree *wintree_create(const int *keys, int n, struct op_stats *st)
{
    struct wintree *wt;

    if (keys == NULL || n < 1)
        return NULL;

    wt = malloc(sizeof(*wt));
    if (wt == NULL)
        return NULL;

    wt->n = n;
    wt->keys = malloc((size_t)n * sizeof(*wt->keys));
    wt->tree = malloc((size_t)n * sizeof(*wt->tree));
    if (wt->keys == NULL || wt->tree == NULL) {
        free(wt->keys);
        free(wt->tree);
        free(wt);
        return NULL;
    }

    wintree_rebuild(wt, keys, st);
    return wt;
}

void wintree_free(struct wintree *wt)
{
    if (wt == NULL)
        return;
    free(wt->keys);
    free(wt->tree);
    free(wt);
}

int wintree_min(const struct wintree *wt, int *out_key, int *out_index)
{
    int win;

    if (wt == NULL || wt->n < 1)
        return -1;

    win = (wt->n == 1) ? 0 : wt->tree[1];
    if (out_index != NULL)
        *out_index = win;
    if (out_key != NULL)
        *out_key = wt->keys[win];
    return 0;
}

static void wintree_replay_stats(struct wintree *wt, int leaf_idx, int new_key,
                                 struct op_stats *st)
{
    int n = wt->n;
    int cur_idx = leaf_idx;
    int cur_key = new_key;
    int pos = n + leaf_idx;
    uint64_t cmp = 0;
    uint64_t rd = 0;
    uint64_t wr = 0;

    wt->keys[leaf_idx] = new_key;
    wr++;

    while (pos > 1) {
        int sib = pos ^ 1;
        int sib_idx;
        int sib_key;

        if (sib >= n) {
            sib_idx = sib - n;
        } else {
            sib_idx = wt->tree[sib];
            rd++;
        }

        sib_key = wt->keys[sib_idx];
        rd++;

        cmp++;
        if ((pos & 1) == 0) {
            if (sib_key < cur_key) {
                cur_idx = sib_idx;
                cur_key = sib_key;
            }
        } else {
            if (sib_key <= cur_key) {
                cur_idx = sib_idx;
                cur_key = sib_key;
            }
        }

        pos >>= 1;
        wt->tree[pos] = cur_idx;
        wr++;
    }

    if (st != NULL) {
        st->comparisons += cmp;
        st->mem_reads += rd;
        st->mem_writes += wr;
    }
}

int wintree_update_leaf(struct wintree *wt, int leaf_idx, int new_key,
                        struct op_stats *st)
{
    if (wt == NULL || leaf_idx < 0 || leaf_idx >= wt->n)
        return -1;

    wintree_replay_stats(wt, leaf_idx, new_key, st);
    return 0;
}

/* Чистая версия без счетчиков для точного измерения времени (get_t) */
int wintree_replace_root(struct wintree *wt, int new_key)
{
    int n = wt->n;
    int win;
    int old_min;
    int cur_idx;
    int cur_key;
    int pos;

    if (n == 1) {
        old_min = wt->keys[0];
        wt->keys[0] = new_key;
        return old_min;
    }

    win = wt->tree[1];
    old_min = wt->keys[win];
    wt->keys[win] = new_key;

    cur_idx = win;
    cur_key = new_key;
    pos = n + win;

    while (pos > 1) {
        int sib = pos ^ 1;
        int sib_idx = (sib >= n) ? (sib - n) : wt->tree[sib];
        int sib_key = wt->keys[sib_idx];

        if ((pos & 1) == 0) {
            if (sib_key < cur_key) {
                cur_idx = sib_idx;
                cur_key = sib_key;
            }
        } else {
            if (sib_key <= cur_key) {
                cur_idx = sib_idx;
                cur_key = sib_key;
            }
        }

        pos >>= 1;
        wt->tree[pos] = cur_idx;
    }

    return old_min;
}

/* Инструментированная версия для точного подсчета сравнений и обращений к памяти */
int wintree_replace_root_stats(struct wintree *wt, int new_key, struct op_stats *st)
{
    int win;
    int old_min;

    if (wt->n == 1) {
        old_min = wt->keys[0];
        wt->keys[0] = new_key;
        if (st != NULL) {
            st->mem_reads += 1;
            st->mem_writes += 1;
        }
        return old_min;
    }

    win = wt->tree[1];
    old_min = wt->keys[win];
    if (st != NULL)
        st->mem_reads += 2;

    wintree_replay_stats(wt, win, new_key, st);
    return old_min;
}

size_t wintree_bytes(const struct wintree *wt)
{
    if (wt == NULL)
        return 0;
    return sizeof(*wt) +
           (size_t)wt->n * sizeof(*wt->keys) +
           (size_t)wt->n * sizeof(*wt->tree);
}

static void wintree_print_rec(const struct wintree *wt, int v, int depth, FILE *out)
{
    int n = wt->n;
    int i;

    if (v >= 2 * n)
        return;

    if (v < n)
        wintree_print_rec(wt, 2 * v + 1, depth + 1, out);

    for (i = 0; i < depth; i++)
        fprintf(out, "          ");

    if (v < n) {
        int win = wt->tree[v];
        fprintf(out, "[#%d: %d]\n", win, wt->keys[win]);
    } else {
        int leaf = v - n;
        fprintf(out, "(*%d: %d)\n", leaf, wt->keys[leaf]);
    }

    if (v < n)
        wintree_print_rec(wt, 2 * v, depth + 1, out);
}

void wintree_print(const struct wintree *wt, FILE *out)
{
    if (wt == NULL || out == NULL)
        return;

    if (wt->n == 1) {
        fprintf(out, "(*0: %d)\n", wt->keys[0]);
        return;
    }
    wintree_print_rec(wt, 1, 0, out);
}

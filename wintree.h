#ifndef WINTREE_H
#define WINTREE_H

#include <stddef.h>
#include <stdio.h>
#include "stats.h"

/*
 * Дерево турниров (дерево победителей, Winner Tree).
 * Листья хранятся в массиве keys[0 .. n-1].
 * Внутренние узлы хранятся в массиве tree[1 .. n-1] и содержат индекс
 * победившего листа (участника с минимальным ключом в поддереве).
 */
struct wintree {
    int n;          /* Количество листьев (участников турнира) */
    int *keys;      /* Ключи участников [0 .. n-1] */
    int *tree;      /* Индексы победителей внутренних матчей [1 .. n-1] */
};

struct wintree *wintree_create(const int *keys, int n, struct op_stats *st);
void wintree_rebuild(struct wintree *wt, const int *keys, struct op_stats *st);
void wintree_free(struct wintree *wt);

int wintree_min(const struct wintree *wt, int *out_key, int *out_index);
int wintree_update_leaf(struct wintree *wt, int leaf_idx, int new_key,
                        struct op_stats *st);

/* Замена текущего победителя (корня) новым ключом с переигровкой пути к корню */
int wintree_replace_root(struct wintree *wt, int new_key);
int wintree_replace_root_stats(struct wintree *wt, int new_key, struct op_stats *st);

size_t wintree_bytes(const struct wintree *wt);
void wintree_print(const struct wintree *wt, FILE *out);

#endif

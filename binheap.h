#ifndef BINHEAP_H
#define BINHEAP_H

#include <stddef.h>
#include <stdio.h>
#include "stats.h"

/* Бинарная неубывающая куча (binary min-heap) на динамическом массиве */
struct binheap {
    int maxsize;    /* Выделенная емкость массива */
    int nnodes;     /* Текущее количество элементов */
    int *keys;      /* Массив ключей [0 .. nnodes-1] */
};

struct binheap *binheap_create(int maxsize);
struct binheap *binheap_build(const int *keys, int n, struct op_stats *st);
void binheap_free(struct binheap *bh);

int binheap_insert(struct binheap *bh, int key, struct op_stats *st);
int binheap_min(const struct binheap *bh, int *out_key);
int binheap_extract_min(struct binheap *bh, struct op_stats *st);

/* Замена корневого (минимального) элемента новым ключом с восстановлением кучи */
int binheap_replace_root(struct binheap *bh, int new_key);
int binheap_replace_root_stats(struct binheap *bh, int new_key, struct op_stats *st);

size_t binheap_bytes(const struct binheap *bh);
void binheap_print(const struct binheap *bh, FILE *out);

#endif

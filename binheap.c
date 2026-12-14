#include "binheap.h"
#include <stdlib.h>

struct binheap *binheap_create(int maxsize)
{
    struct binheap *bh;

    if (maxsize < 1)
        maxsize = 1;

    bh = malloc(sizeof(*bh));
    if (bh == NULL)
        return NULL;

    bh->maxsize = maxsize;
    bh->nnodes = 0;
    bh->keys = malloc((size_t)maxsize * sizeof(*bh->keys));
    if (bh->keys == NULL) {
        free(bh);
        return NULL;
    }

    return bh;
}

static void binheap_sift_down_stats(struct binheap *bh, int i, int key,
                                    struct op_stats *st)
{
    int n = bh->nnodes;
    uint64_t cmp = 0;
    uint64_t rd = 0;
    uint64_t wr = 0;

    for (;;) {
        int left = 2 * i + 1;
        int right;
        int smallest;
        int min_child;

        if (left >= n)
            break;

        right = left + 1;
        smallest = left;
        min_child = bh->keys[left];
        rd++;

        if (right < n) {
            int r_key = bh->keys[right];
            rd++;
            cmp++;
            if (r_key < min_child) {
                smallest = right;
                min_child = r_key;
            }
        }

        cmp++;
        if (key <= min_child)
            break;

        bh->keys[i] = min_child;
        wr++;
        i = smallest;
    }

    bh->keys[i] = key;
    wr++;

    if (st != NULL) {
        st->comparisons += cmp;
        st->mem_reads += rd;
        st->mem_writes += wr;
    }
}

struct binheap *binheap_build(const int *keys, int n, struct op_stats *st)
{
    struct binheap *bh;
    int i;

    if (keys == NULL || n < 1)
        return NULL;

    bh = binheap_create(n);
    if (bh == NULL)
        return NULL;

    for (i = 0; i < n; i++)
        bh->keys[i] = keys[i];
    bh->nnodes = n;

    if (st != NULL)
        st->mem_writes += (uint64_t)n;

    /* Алгоритм Флойда построения кучи снизу вверх за O(n) */
    for (i = n / 2 - 1; i >= 0; i--) {
        int cur = bh->keys[i];
        if (st != NULL)
            st->mem_reads++;
        binheap_sift_down_stats(bh, i, cur, st);
    }

    return bh;
}

void binheap_free(struct binheap *bh)
{
    if (bh == NULL)
        return;
    free(bh->keys);
    free(bh);
}

static int binheap_grow(struct binheap *bh)
{
    int newmax = bh->maxsize * 2;
    int *newkeys = realloc(bh->keys, (size_t)newmax * sizeof(*newkeys));

    if (newkeys == NULL)
        return -1;

    bh->keys = newkeys;
    bh->maxsize = newmax;
    return 0;
}

int binheap_insert(struct binheap *bh, int key, struct op_stats *st)
{
    int i;
    uint64_t cmp = 0;
    uint64_t rd = 0;
    uint64_t wr = 0;

    if (bh == NULL)
        return -1;

    if (bh->nnodes >= bh->maxsize) {
        if (binheap_grow(bh) != 0)
            return -1;
    }

    i = bh->nnodes++;
    while (i > 0) {
        int parent = (i - 1) / 2;
        int p_key = bh->keys[parent];
        rd++;
        cmp++;
        if (p_key <= key)
            break;
        bh->keys[i] = p_key;
        wr++;
        i = parent;
    }

    bh->keys[i] = key;
    wr++;

    if (st != NULL) {
        st->comparisons += cmp;
        st->mem_reads += rd;
        st->mem_writes += wr;
    }

    return 0;
}

int binheap_min(const struct binheap *bh, int *out_key)
{
    if (bh == NULL || bh->nnodes == 0)
        return -1;
    if (out_key != NULL)
        *out_key = bh->keys[0];
    return 0;
}

int binheap_extract_min(struct binheap *bh, struct op_stats *st)
{
    int min_val;

    if (bh == NULL || bh->nnodes == 0)
        return 0;

    min_val = bh->keys[0];
    if (st != NULL)
        st->mem_reads++;

    bh->nnodes--;
    if (bh->nnodes > 0) {
        int last = bh->keys[bh->nnodes];
        if (st != NULL)
            st->mem_reads++;
        binheap_sift_down_stats(bh, 0, last, st);
    }

    return min_val;
}

/* Чистая версия без счетчиков для точного измерения времени (get_t) */
int binheap_replace_root(struct binheap *bh, int new_key)
{
    int old_min = bh->keys[0];
    int n = bh->nnodes;
    int i = 0;

    for (;;) {
        int left = 2 * i + 1;
        int right;
        int smallest;
        int min_child;

        if (left >= n)
            break;

        right = left + 1;
        smallest = left;
        min_child = bh->keys[left];

        if (right < n) {
            int r_key = bh->keys[right];
            if (r_key < min_child) {
                smallest = right;
                min_child = r_key;
            }
        }

        if (new_key <= min_child)
            break;

        bh->keys[i] = min_child;
        i = smallest;
    }

    bh->keys[i] = new_key;
    return old_min;
}

/* Инструментированная версия для точного подсчета сравнений и обращений к памяти */
int binheap_replace_root_stats(struct binheap *bh, int new_key, struct op_stats *st)
{
    int old_min = bh->keys[0];

    if (st != NULL)
        st->mem_reads++;

    binheap_sift_down_stats(bh, 0, new_key, st);
    return old_min;
}

size_t binheap_bytes(const struct binheap *bh)
{
    if (bh == NULL)
        return 0;
    return sizeof(*bh) + (size_t)bh->maxsize * sizeof(*bh->keys);
}

static void binheap_print_rec(const struct binheap *bh, int idx, int depth, FILE *out)
{
    int i;

    if (idx >= bh->nnodes)
        return;

    binheap_print_rec(bh, 2 * idx + 2, depth + 1, out);

    for (i = 0; i < depth; i++)
        fprintf(out, "        ");
    fprintf(out, "[%d]: %d\n", idx, bh->keys[idx]);

    binheap_print_rec(bh, 2 * idx + 1, depth + 1, out);
}

void binheap_print(const struct binheap *bh, FILE *out)
{
    if (bh == NULL || out == NULL)
        return;
    binheap_print_rec(bh, 0, 0, out);
}

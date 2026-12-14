#define _GNU_SOURCE

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "meterlib.h"
#include "binheap.h"
#include "wintree.h"
#include "stats.h"

#define MIN_KEY 10000
#define MAX_KEY 1000000
#define OPS_COUNT 50000
#define TIMING_TRIALS 5

static const int sizes[] = {
    10000, 20000, 40000, 60000, 80000, 100000,
    120000, 140000, 160000, 180000, 200000
};
#define NSIZES ((int)(sizeof(sizes) / sizeof(sizes[0])))

struct exp_row {
    int n;
    double bh_cmp;
    double wt_cmp;
    double bh_reads;
    double wt_reads;
    double bh_writes;
    double wt_writes;
    double bh_mem;
    double wt_mem;
    double bh_time_ns;
    double wt_time_ns;
    size_t bh_bytes;
    size_t wt_bytes;
};

static int *alloc_ints(int n)
{
    int *arr = malloc((size_t)n * sizeof(*arr));
    if (arr == NULL) {
        fprintf(stderr, "Out of memory (%d ints)\n", n);
        exit(EXIT_FAILURE);
    }
    return arr;
}

static int *gen_random_keys(int n, int min_val, int max_val)
{
    int *keys = alloc_ints(n);
    int i;

    for (i = 0; i < n; i++)
        keys[i] = getrand(min_val, max_val);

    return keys;
}

static int *gen_increasing_keys(int n, int start_val)
{
    int *keys = alloc_ints(n);
    int i;

    for (i = 0; i < n; i++)
        keys[i] = start_val + i + 1;

    return keys;
}

static int cmp_double(const void *a, const void *b)
{
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

static int verify_pair_sequence(const int *init_keys, int n,
                                const int *new_keys, int k)
{
    struct binheap *bh = binheap_build(init_keys, n, NULL);
    struct wintree *wt = wintree_create(init_keys, n, NULL);
    struct op_stats st_bh;
    struct op_stats st_wt;
    int prev = INT_MIN;
    int i;
    int ok = 1;

    if (bh == NULL || wt == NULL) {
        binheap_free(bh);
        wintree_free(wt);
        return 0;
    }

    stats_reset(&st_bh);
    stats_reset(&st_wt);

    for (i = 0; i < k; i++) {
        int a = (i & 1) ? binheap_replace_root_stats(bh, new_keys[i], &st_bh)
                        : binheap_replace_root(bh, new_keys[i]);
        int b = (i & 1) ? wintree_replace_root_stats(wt, new_keys[i], &st_wt)
                        : wintree_replace_root(wt, new_keys[i]);
        int bh_min_val = 0;
        int wt_min_val = 0;

        if (a != b) {
            ok = 0;
            break;
        }
        if (binheap_min(bh, &bh_min_val) != 0 ||
            wintree_min(wt, &wt_min_val, NULL) != 0 ||
            bh_min_val != wt_min_val) {
            ok = 0;
            break;
        }
    }

    for (i = 0; ok && i < n; i++) {
        int a = binheap_replace_root(bh, INT_MAX);
        int b = wintree_replace_root(wt, INT_MAX);
        if (a != b || a < prev) {
            ok = 0;
            break;
        }
        prev = a;
    }

    binheap_free(bh);
    wintree_free(wt);
    return ok;
}

static void self_test(void)
{
    int demo_keys[] = {42, 15, 28, 7, 19, 33, 12};
    int demo_n = (int)(sizeof(demo_keys) / sizeof(demo_keys[0]));
    int single_key[] = {10};
    int single_new[] = {25, 3, 3, 100};
    int test_sizes[] = {1, 2, 5, 7, 13, 32, 64};
    int s;
    int ok = 1;

    if (!verify_pair_sequence(single_key, 1, single_new, 4))
        ok = 0;

    for (s = 0; s < (int)(sizeof(test_sizes) / sizeof(test_sizes[0])); s++) {
        int n = test_sizes[s];
        int *init = gen_random_keys(n, -50, 50);
        int *repl = gen_random_keys(100, -50, 50);

        if (!verify_pair_sequence(init, n, repl, 100))
            ok = 0;

        free(init);
        free(repl);
    }

    if (ok) {
        struct op_stats st_bh;
        struct op_stats st_wt;
        struct binheap *bh;
        struct wintree *wt;
        int old_bh;
        int old_wt;

        stats_reset(&st_bh);
        stats_reset(&st_wt);

        bh = binheap_build(demo_keys, demo_n, &st_bh);
        wt = wintree_create(demo_keys, demo_n, &st_wt);

        puts("=== Пример структур (n = 7) до замены корня ===");
        puts("Бинарная куча:");
        binheap_print(bh, stdout);
        puts("Дерево турниров:");
        wintree_print(wt, stdout);

        stats_reset(&st_bh);
        stats_reset(&st_wt);
        old_bh = binheap_replace_root_stats(bh, 30, &st_bh);
        old_wt = wintree_replace_root_stats(wt, 30, &st_wt);

        printf("Замена корня (старый min = %d/%d, новый ключ = 30):\n", old_bh, old_wt);
        printf("  Бинарная куча:   сравнения=%llu, чтения=%llu, записи=%llu, всего_память=%llu\n",
               (unsigned long long)st_bh.comparisons,
               (unsigned long long)st_bh.mem_reads,
               (unsigned long long)st_bh.mem_writes,
               (unsigned long long)stats_mem_total(&st_bh));
        printf("  Дерево турниров: сравнения=%llu, чтения=%llu, записи=%llu, всего_память=%llu\n",
               (unsigned long long)st_wt.comparisons,
               (unsigned long long)st_wt.mem_reads,
               (unsigned long long)st_wt.mem_writes,
               (unsigned long long)stats_mem_total(&st_wt));

        binheap_free(bh);
        wintree_free(wt);
    }

    if (ok) {
        puts("Self-test: OK");
    } else {
        puts("Self-test: FAILED");
        exit(EXIT_FAILURE);
    }
}

static struct exp_row measure_case(int n, int worst_case)
{
    struct exp_row row;
    int *init_keys = gen_random_keys(n, MIN_KEY, MAX_KEY);
    int *deltas = worst_case
                      ? gen_increasing_keys(OPS_COUNT, MAX_KEY)
                      : gen_random_keys(OPS_COUNT, 1, MAX_KEY);
    struct binheap *bh;
    struct wintree *wt;
    struct op_stats st_bh;
    struct op_stats st_wt;
    double bh_trials[TIMING_TRIALS];
    double wt_trials[TIMING_TRIALS];
    volatile long long sink = 0;
    int prev_min;
    int i;
    int t;

    row.n = n;

    /* 1. Точный подсчет сравнений и обращений к памяти */
    stats_reset(&st_bh);
    stats_reset(&st_wt);
    bh = binheap_build(init_keys, n, NULL);
    wt = wintree_create(init_keys, n, NULL);
    if (bh == NULL || wt == NULL) {
        fprintf(stderr, "Allocation failed for n=%d\n", n);
        exit(EXIT_FAILURE);
    }

    row.bh_bytes = binheap_bytes(bh);
    row.wt_bytes = wintree_bytes(wt);
    prev_min = MIN_KEY;

    for (i = 0; i < OPS_COUNT; i++) {
        int new_key = worst_case ? deltas[i] : (prev_min + deltas[i]);
        int a = binheap_replace_root_stats(bh, new_key, &st_bh);
        int b = wintree_replace_root_stats(wt, new_key, &st_wt);
        if (a != b) {
            fprintf(stderr, "Mismatch at n=%d step=%d: %d vs %d\n", n, i, a, b);
            exit(EXIT_FAILURE);
        }
        prev_min = a;
        sink += a;
    }

    row.bh_cmp = (double)st_bh.comparisons / OPS_COUNT;
    row.wt_cmp = (double)st_wt.comparisons / OPS_COUNT;
    row.bh_reads = (double)st_bh.mem_reads / OPS_COUNT;
    row.wt_reads = (double)st_wt.mem_reads / OPS_COUNT;
    row.bh_writes = (double)st_bh.mem_writes / OPS_COUNT;
    row.wt_writes = (double)st_wt.mem_writes / OPS_COUNT;
    row.bh_mem = (double)stats_mem_total(&st_bh) / OPS_COUNT;
    row.wt_mem = (double)stats_mem_total(&st_wt) / OPS_COUNT;

    binheap_free(bh);
    wintree_free(wt);

    /* 2. Прогрев перед замером времени */
    bh = binheap_build(init_keys, n, NULL);
    wt = wintree_create(init_keys, n, NULL);
    prev_min = MIN_KEY;
    for (i = 0; i < 1000 && i < OPS_COUNT; i++) {
        int new_key = worst_case ? deltas[i] : (prev_min + deltas[i]);
        prev_min = binheap_replace_root(bh, new_key);
        sink += wintree_replace_root(wt, new_key);
    }
    binheap_free(bh);
    wintree_free(wt);

    /* 3. Замер чистого времени выполнения (без счетчиков) */
    for (t = 0; t < TIMING_TRIALS; t++) {
        struct timespec start;
        struct timespec end;
        long long acc = 0;
        int cur_min = MIN_KEY;

        bh = binheap_build(init_keys, n, NULL);
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);
        if (worst_case) {
            for (i = 0; i < OPS_COUNT; i++)
                acc += binheap_replace_root(bh, deltas[i]);
        } else {
            for (i = 0; i < OPS_COUNT; i++) {
                cur_min = binheap_replace_root(bh, cur_min + deltas[i]);
                acc += cur_min;
            }
        }
        clock_gettime(CLOCK_MONOTONIC_RAW, &end);
        sink += acc;
        bh_trials[t] = (get_t(start, end) * 1000.0) / OPS_COUNT;
        binheap_free(bh);

        acc = 0;
        cur_min = MIN_KEY;
        wt = wintree_create(init_keys, n, NULL);
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);
        if (worst_case) {
            for (i = 0; i < OPS_COUNT; i++)
                acc += wintree_replace_root(wt, deltas[i]);
        } else {
            for (i = 0; i < OPS_COUNT; i++) {
                cur_min = wintree_replace_root(wt, cur_min + deltas[i]);
                acc += cur_min;
            }
        }
        clock_gettime(CLOCK_MONOTONIC_RAW, &end);
        sink += acc;
        wt_trials[t] = (get_t(start, end) * 1000.0) / OPS_COUNT;
        wintree_free(wt);
    }

    qsort(bh_trials, TIMING_TRIALS, sizeof(bh_trials[0]), cmp_double);
    qsort(wt_trials, TIMING_TRIALS, sizeof(wt_trials[0]), cmp_double);
    row.bh_time_ns = bh_trials[TIMING_TRIALS / 2];
    row.wt_time_ns = wt_trials[TIMING_TRIALS / 2];

    (void)sink;
    free(init_keys);
    free(deltas);
    return row;
}

static void write_dat_file(const char *filename, const struct exp_row *rows, int count)
{
    FILE *f = fopen(filename, "w");
    int i;

    if (f == NULL) {
        fprintf(stderr, "Cannot open %s for writing\n", filename);
        exit(EXIT_FAILURE);
    }

    fprintf(f, "# n bh_cmp wt_cmp bh_reads wt_reads bh_writes wt_writes "
               "bh_mem wt_mem bh_time_ns wt_time_ns bh_bytes wt_bytes\n");
    for (i = 0; i < count; i++) {
        fprintf(f, "%d %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.2f %.2f %zu %zu\n",
                rows[i].n,
                rows[i].bh_cmp, rows[i].wt_cmp,
                rows[i].bh_reads, rows[i].wt_reads,
                rows[i].bh_writes, rows[i].wt_writes,
                rows[i].bh_mem, rows[i].wt_mem,
                rows[i].bh_time_ns, rows[i].wt_time_ns,
                rows[i].bh_bytes, rows[i].wt_bytes);
    }

    fclose(f);
}

static void print_stats_table(const char *title, const struct exp_row *rows, int count)
{
    int i;

    puts("");
    puts(title);
    printf("%-8s %-10s %-10s %-10s %-10s %-10s %-10s %-11s %-11s\n",
           "n", "BH_cmp", "WT_cmp", "BH_read", "WT_read",
           "BH_write", "WT_write", "BH_mem_ops", "WT_mem_ops");
    for (i = 0; i < count; i++) {
        printf("%-8d %-10.2f %-10.2f %-10.2f %-10.2f %-10.2f %-10.2f %-11.2f %-11.2f\n",
               rows[i].n,
               rows[i].bh_cmp, rows[i].wt_cmp,
               rows[i].bh_reads, rows[i].wt_reads,
               rows[i].bh_writes, rows[i].wt_writes,
               rows[i].bh_mem, rows[i].wt_mem);
    }
}

static void print_perf_mem_table(const struct exp_row *rand_rows,
                                 const struct exp_row *worst_rows, int count)
{
    int i;

    puts("");
    puts("Таблица 3. Среднее время одной замены корня (нс) и объем памяти структур");
    printf("%-8s %-13s %-13s %-13s %-13s %-12s %-12s\n",
           "n", "BH_rand_ns", "WT_rand_ns", "BH_worst_ns", "WT_worst_ns",
           "BH_mem_KB", "WT_mem_KB");
    for (i = 0; i < count; i++) {
        printf("%-8d %-13.2f %-13.2f %-13.2f %-13.2f %-12.2f %-12.2f\n",
               rand_rows[i].n,
               rand_rows[i].bh_time_ns, rand_rows[i].wt_time_ns,
               worst_rows[i].bh_time_ns, worst_rows[i].wt_time_ns,
               rand_rows[i].bh_bytes / 1024.0, rand_rows[i].wt_bytes / 1024.0);
    }
}

int main(void)
{
    struct exp_row rand_rows[NSIZES];
    struct exp_row worst_rows[NSIZES];
    int s;

    srand(123);

    self_test();

    for (s = 0; s < NSIZES; s++) {
        rand_rows[s] = measure_case(sizes[s], 0);
        worst_rows[s] = measure_case(sizes[s], 1);
    }

    print_stats_table(
        "Таблица 1. Замена корня (случайный новый ключ, среднее на 1 операцию)",
        rand_rows, NSIZES);
    print_stats_table(
        "Таблица 2. Замена корня (увеличивающийся новый ключ — худший случай, среднее на 1 оп.)",
        worst_rows, NSIZES);
    print_perf_mem_table(rand_rows, worst_rows, NSIZES);

    write_dat_file("replace_rand.dat", rand_rows, NSIZES);
    write_dat_file("replace_worst.dat", worst_rows, NSIZES);

    return EXIT_SUCCESS;
}

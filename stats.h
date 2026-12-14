#ifndef STATS_H
#define STATS_H

#include <stdint.h>

/* Счетчики элементарных операций для экспериментального сравнения */
struct op_stats {
    uint64_t comparisons;   /* Количество сравнений ключей */
    uint64_t mem_reads;     /* Количество чтений из массивов в памяти */
    uint64_t mem_writes;    /* Количество записей в массивы в памяти */
};

static inline void stats_reset(struct op_stats *st)
{
    if (st == 0)
        return;
    st->comparisons = 0;
    st->mem_reads = 0;
    st->mem_writes = 0;
}

static inline uint64_t stats_mem_total(const struct op_stats *st)
{
    if (st == 0)
        return 0;
    return st->mem_reads + st->mem_writes;
}

#endif

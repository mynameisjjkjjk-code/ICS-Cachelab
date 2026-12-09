/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

/* A miss during the second pass proves that the working set did not fit. */
static int fits(uint32_t stride, int count)
{
    cache_flush();
    for (int i = 0; i < count; ++i)
        cache_load((uint32_t)i * stride);
    for (int i = 0; i < count; ++i)
        if (!cache_load((uint32_t)i * stride))
            return 0;
    return 1;
}

static int infer_policy(uint32_t stride, int ways)
{
    int lru_possible = 1;
    int fifo_possible = 1;

    if (ways == 1)
        return POLICY_LRU;

    /* A hit on block 0 makes block 1 oldest under LRU only. */
    for (int trial = 0; trial < 128; ++trial) {
        int probe = trial % 2;
        cache_flush();
        for (int i = 0; i < ways; ++i)
            cache_load((uint32_t)i * stride);
        cache_load(0);
        cache_load((uint32_t)ways * stride);

        /* Probe one block so earlier probes cannot affect the victim. */
        int hit = cache_load((uint32_t)probe * stride);
        lru_possible &= hit == (probe == 0);
        fifo_possible &= hit == (probe == 1);
        if (!lru_possible && !fifo_possible)
            return POLICY_RANDOM;
    }
    return lru_possible ? POLICY_LRU : POLICY_FIFO;
}

void solve(void)
{
    int b = 0;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* The maximum set-index width makes this stride congruent for all caches. */
    uint32_t stride = UINT32_C(1) << (b + 9);
    int ways = 1;
    while (ways < 16 && fits(stride, ways + 1))
        ++ways;

    int s = 1;
    while (fits(UINT32_C(1) << (b + s), ways + 1))
        ++s;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = infer_policy(UINT32_C(1) << (b + s), ways);
    report(b, s, ways, policy, write_allocate);
}

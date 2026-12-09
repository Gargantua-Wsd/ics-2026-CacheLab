/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

static uint32_t same_set_addr(int idx, int shift)
{
    return (uint32_t)idx << shift;
}

// 连续跑trials轮：装入M个块再回读第0块，全命中才返回1
static int all_fit(int M, int shift, int trials)
{
    int t, j;

    for (t = 0; t < trials; t++) {
        cache_flush();
        for (j = 0; j < M; j++)
            cache_load(same_set_addr(j, shift));
        if (!cache_load(same_set_addr(0, shift)))
            return 0;
    }
    return 1;
}

static int detect_E(int b)
{
    static const int candidates[] = {1, 2, 3, 4, 5, 6, 8, 12, 16};
    int shift = b + 9; // s<=9，步长取2^(b+9)保证全落在第0组
    int E = 16;
    int i;

    for (i = 0; i < 9; i++) {
        int cand = candidates[i];
        if (!all_fit(cand + 1, shift, 240)) {
            E = cand;
            break;
        }
    }
    return E;
}

static int detect_s(int b, int E)
{
    int t;

    // t==s 时 E+1 个块第一次全挤进第0组，触发替换
    for (t = 1; t <= 9; t++) {
        if (!all_fit(E + 1, b + t, 240))
            return t;
    }
    return 9;
}

static int detect_write_allocate(void)
{
    cache_flush();
    cache_store(0);
    return cache_load(0) ? 1 : 0;
}

static int detect_policy(int b, int s, int E)
{
    int shift = b + s;
    int rounds = 50;
    int hits0 = 0, hits1 = 0;
    int t, j;

    if (E <= 1)
        return POLICY_LRU;

    for (t = 0; t < rounds; t++) {
        cache_flush();
        for (j = 0; j < E; j++)
            cache_load(same_set_addr(j, shift));   /* 0..E-1 先把第 0 组填满 */
        cache_load(same_set_addr(0, shift));       /* 读一次块 0：LRU 会更新顺序，FIFO 不变 */
        cache_load(same_set_addr(E, shift));       /* 再塞进块 E，触发替换 */
        if (cache_load(same_set_addr(0, shift)))
            hits0++;
    }

    if (hits0 == 0)
        return POLICY_FIFO;
    if (hits0 < rounds)
        return POLICY_RANDOM;

    // E=16时RANDOM也有小概率50轮都不踢块0，再补测50轮看块1(LRU必踢块1)
    for (t = 0; t < rounds; t++) {
        cache_flush();
        for (j = 0; j < E; j++)
            cache_load(same_set_addr(j, shift));
        cache_load(same_set_addr(0, shift));
        cache_load(same_set_addr(E, shift));
        if (cache_load(same_set_addr(1, shift)))
            hits1++;
    }

    return (hits1 == 0) ? POLICY_LRU : POLICY_RANDOM;
}

void solve(void)
{
    int b = 0;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    int E = detect_E(b);
    int s = detect_s(b, E);
    int wa = detect_write_allocate();
    int policy = detect_policy(b, s, E);

    report(b, s, E, policy, wa);
}

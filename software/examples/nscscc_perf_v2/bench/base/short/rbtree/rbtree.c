#include "bench_common.h"

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 20u
#else
#define FULL_ROUNDS 120u
#endif
#endif

/* 16384 nodes * 32 bytes = 512 KiB (spills 8/16/32 KiB D-Caches) */
#define N_NODES 16384u
#define N_WAYS  8u
#define N_BATCHES 512u

typedef struct TreeNode {
    uint32_t key;
    uint32_t val;
    struct TreeNode *left;
    struct TreeNode *right;
    uint32_t pad[4];
} TreeNode;

static TreeNode nodes[N_NODES];
static uint32_t perm[N_NODES];
static uint32_t queries[N_BATCHES * N_WAYS];

static TreeNode *build_balanced(uint32_t lo, uint32_t hi, uint32_t *cursor)
{
    if (lo > hi) return (TreeNode *)0;
    uint32_t mid = lo + ((hi - lo) >> 1);
    TreeNode *nd = &nodes[perm[(*cursor)++]];
    nd->key = mid;
    nd->val = (mid * 2654435761u) ^ 0xA5A55A5Au;
    nd->left = (mid > lo) ? build_balanced(lo, mid - 1u, cursor) : (TreeNode *)0;
    nd->right = (mid < hi) ? build_balanced(mid + 1u, hi, cursor) : (TreeNode *)0;
    return nd;
}

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t rounds = simu ? 1u : FULL_ROUNDS;

    /* Pre-ROI: Fisher-Yates shuffle of node pool so tree pointers chase randomly across 512 KiB */
    for (uint32_t i = 0; i < N_NODES; ++i) perm[i] = i;
    uint32_t rng = 0x51F09C33u;
    for (uint32_t i = N_NODES - 1u; i > 0u; --i) {
        rng = rng * 1664525u + 1013904223u;
        uint32_t j = (rng >> 8) % (i + 1u);
        uint32_t tmp = perm[i];
        perm[i] = perm[j];
        perm[j] = tmp;
    }

    uint32_t cursor = 0;
    TreeNode *root = build_balanced(0u, N_NODES - 1u, &cursor);

    for (uint32_t i = 0; i < N_BATCHES * N_WAYS; ++i) {
        rng = rng * 1664525u + 1013904223u;
        queries[i] = (rng >> 10) & (N_NODES - 1u);
    }

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    uint64_t total_sum = 0;
    for (uint32_t rd = 0; rd < rounds; ++rd) {
        uint32_t rd_xor = (rd * 7919u) & (N_NODES - 1u);
        for (uint32_t b = 0; b < N_BATCHES; ++b) {
            TreeNode *cur[N_WAYS];
            uint32_t qk[N_WAYS];
            uint32_t base = b * N_WAYS;
            for (uint32_t w = 0; w < N_WAYS; ++w) {
                cur[w] = root;
                qk[w] = queries[base + w] ^ rd_xor;
            }
            /* 8-way interleaved pointer chasing: exposes 8 independent misses per hop */
            for (int hop = 0; hop < 15; ++hop) {
                int any_active = 0;
                for (uint32_t w = 0; w < N_WAYS; ++w) {
                    TreeNode *nd = cur[w];
                    if (nd) {
                        any_active = 1;
                        uint32_t nk = nd->key;
                        if (qk[w] == nk) {
                            total_sum += nd->val;
                            cur[w] = (TreeNode *)0;
                        } else if (qk[w] < nk) {
                            cur[w] = nd->left;
                        } else {
                            cur[w] = nd->right;
                        }
                    }
                }
                if (!any_active) break;
            }
        }
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    uint64_t ref_sum = 0;
    for (uint32_t rd = 0; rd < rounds; ++rd) {
        uint32_t rd_xor = (rd * 7919u) & (N_NODES - 1u);
        for (uint32_t i = 0; i < N_BATCHES * N_WAYS; ++i) {
            uint32_t k = queries[i] ^ rd_xor;
            ref_sum += (k * 2654435761u) ^ 0xA5A55A5Au;
        }
    }

    int ok = (total_sum == ref_sum) ? 1 : 0;
    bench_finish(ok, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

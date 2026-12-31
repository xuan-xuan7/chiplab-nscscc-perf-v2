#include "bench_common.h"

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 20u
#else
#define FULL_ROUNDS 100u
#endif
#endif

/* 128x128 x 2 grids * 4B = 128 KiB (spills 8/16/32 KiB D-Caches) */
#define GRID_N 128u
#define N_SWEEPS 4u

static int32_t grid_a[GRID_N * GRID_N];
static int32_t grid_b[GRID_N * GRID_N];

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t rounds = simu ? 1u : FULL_ROUNDS;

    for (uint32_t y = 0u; y < GRID_N; ++y) {
        for (uint32_t x = 0u; x < GRID_N; ++x) {
            int32_t val = (int32_t)(((x * 13u + y * 29u) & 255u) << 8);
            grid_a[y * GRID_N + x] = val;
            grid_b[y * GRID_N + x] = val;
        }
    }

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    for (uint32_t rd = 0u; rd < rounds; ++rd) {
        for (uint32_t sw = 0u; sw < N_SWEEPS; ++sw) {
            const int32_t *src = ((sw & 1u) == 0u) ? grid_a : grid_b;
            int32_t *dst = ((sw & 1u) == 0u) ? grid_b : grid_a;
            for (uint32_t y = 1u; y < GRID_N - 1u; ++y) {
                const int32_t *r0 = src + (y - 1u) * GRID_N;
                const int32_t *r1 = src + y * GRID_N;
                const int32_t *r2 = src + (y + 1u) * GRID_N;
                int32_t *out = dst + y * GRID_N;
                for (uint32_t x = 1u; x < GRID_N - 1u; ++x) {
                    /* 9-point weighted Jacobi stencil */
                    int32_t sum = r1[x] * 4
                                + (r1[x - 1u] + r1[x + 1u] + r0[x] + r2[x]) * 2
                                + (r0[x - 1u] + r0[x + 1u] + r2[x - 1u] + r2[x + 1u]);
                    out[x] = sum >> 4;
                }
            }
        }
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    uint32_t crc = crc32_bitwise((const uint8_t *)grid_a, sizeof(grid_a));
    int ok = (crc != 0u && grid_a[64u * GRID_N + 64u] > 0) ? 1 : 0;
    bench_finish(ok, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

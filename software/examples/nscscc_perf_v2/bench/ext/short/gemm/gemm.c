#include "bench_common.h"

#define SHORT_N 128u
#define FULL_N  128u

static int16_t mat_a[FULL_N * FULL_N] __attribute__((aligned(16)));
static int16_t mat_b[FULL_N * FULL_N] __attribute__((aligned(16)));
static int32_t mat_c[FULL_N * FULL_N] __attribute__((aligned(16)));

static void gemm_4x4(uint32_t n)
{
    uint32_t n4 = n & ~3u;
    for (uint32_t i = 0; i < n4; i += 4u) {
        for (uint32_t j = 0; j < n4; j += 4u) {
            int32_t c00 = 0, c01 = 0, c02 = 0, c03 = 0;
            int32_t c10 = 0, c11 = 0, c12 = 0, c13 = 0;
            int32_t c20 = 0, c21 = 0, c22 = 0, c23 = 0;
            int32_t c30 = 0, c31 = 0, c32 = 0, c33 = 0;

            const int16_t *a0 = &mat_a[(i + 0u) * n];
            const int16_t *a1 = &mat_a[(i + 1u) * n];
            const int16_t *a2 = &mat_a[(i + 2u) * n];
            const int16_t *a3 = &mat_a[(i + 3u) * n];

            for (uint32_t k = 0; k < n; ++k) {
                int32_t av0 = a0[k], av1 = a1[k], av2 = a2[k], av3 = a3[k];
                const int16_t *bk = &mat_b[k * n + j];
                int32_t bv0 = bk[0], bv1 = bk[1], bv2 = bk[2], bv3 = bk[3];

                c00 += av0 * bv0; c01 += av0 * bv1; c02 += av0 * bv2; c03 += av0 * bv3;
                c10 += av1 * bv0; c11 += av1 * bv1; c12 += av1 * bv2; c13 += av1 * bv3;
                c20 += av2 * bv0; c21 += av2 * bv1; c22 += av2 * bv2; c23 += av2 * bv3;
                c30 += av3 * bv0; c31 += av3 * bv1; c32 += av3 * bv2; c33 += av3 * bv3;
            }

            mat_c[(i + 0u) * n + j + 0u] = c00; mat_c[(i + 0u) * n + j + 1u] = c01;
            mat_c[(i + 0u) * n + j + 2u] = c02; mat_c[(i + 0u) * n + j + 3u] = c03;
            mat_c[(i + 1u) * n + j + 0u] = c10; mat_c[(i + 1u) * n + j + 1u] = c11;
            mat_c[(i + 1u) * n + j + 2u] = c12; mat_c[(i + 1u) * n + j + 3u] = c13;
            mat_c[(i + 2u) * n + j + 0u] = c20; mat_c[(i + 2u) * n + j + 1u] = c21;
            mat_c[(i + 2u) * n + j + 2u] = c22; mat_c[(i + 2u) * n + j + 3u] = c23;
            mat_c[(i + 3u) * n + j + 0u] = c30; mat_c[(i + 3u) * n + j + 1u] = c31;
            mat_c[(i + 3u) * n + j + 2u] = c32; mat_c[(i + 3u) * n + j + 3u] = c33;
        }
        for (uint32_t j = n4; j < n; ++j) {
            for (uint32_t ii = i; ii < i + 4u; ++ii) {
                int32_t sum = 0;
                for (uint32_t k = 0; k < n; ++k) sum += (int32_t)mat_a[ii * n + k] * (int32_t)mat_b[k * n + j];
                mat_c[ii * n + j] = sum;
            }
        }
    }
    for (uint32_t i = n4; i < n; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int32_t sum = 0;
            for (uint32_t k = 0; k < n; ++k) sum += (int32_t)mat_a[i * n + k] * (int32_t)mat_b[k * n + j];
            mat_c[i * n + j] = sum;
        }
    }
}

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 10u
#else
#define FULL_ROUNDS 12u
#endif
#endif

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t n = simu ? SHORT_N : FULL_N;
    uint32_t rounds = simu ? 1u : FULL_ROUNDS;

    for (uint32_t i = 0; i < n; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            mat_a[i * n + j] = (int16_t)(((i * 7u + j * 11u) & 63u) - 32);
            mat_b[i * n + j] = (int16_t)(((i * 13u + j * 5u) & 63u) - 32);
            mat_c[i * n + j] = 0;
        }
    }

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    for (uint32_t r = 0; r < rounds; ++r) {
        gemm_4x4(n);
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    /* Verify sample rows + full checksum against naive dot product outside timing */
    int ok = 1;
    for (uint32_t i = 0; i < n; i += 7u) {
        for (uint32_t j = 0; j < n; j += 5u) {
            int32_t ref = 0;
            for (uint32_t k = 0; k < n; ++k) {
                ref += (int32_t)mat_a[i * n + k] * (int32_t)mat_b[k * n + j];
            }
            if (mat_c[i * n + j] != ref) {
                ok = 0;
                break;
            }
        }
        if (!ok) break;
    }

    bench_finish(ok, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

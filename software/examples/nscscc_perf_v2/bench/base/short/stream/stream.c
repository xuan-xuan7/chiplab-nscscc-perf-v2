#include "bench_common.h"

/* 3 arrays * 128K * 4B = 1.5 MB total (fits inside 2 MB RAM; blows past L1/L2 caches) */
#define SHORT_ELEMS (32u * 1024u)   /* 384 KB working set in Verilator */
#define FULL_ELEMS  (128u * 1024u)  /* 1.5 MB working set on FPGA */

static int32_t vec_a[FULL_ELEMS] __attribute__((aligned(16)));
static int32_t vec_b[FULL_ELEMS] __attribute__((aligned(16)));
static int32_t vec_c[FULL_ELEMS] __attribute__((aligned(16)));

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 20u
#else
#define FULL_ROUNDS 12u
#endif
#endif

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t n = simu ? SHORT_ELEMS : FULL_ELEMS;
    uint32_t rounds = simu ? 4u : FULL_ROUNDS;
    const int32_t scalar = 3;

    for (uint32_t i = 0; i < n; ++i) {
        vec_a[i] = 0;
        vec_b[i] = (int32_t)(i * 5u + 7u);
        vec_c[i] = (int32_t)(i * 3u - 11u);
    }

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    for (uint32_t r = 0; r < rounds; ++r) {
        int32_t k = scalar + (int32_t)(r & 3u);
        for (uint32_t i = 0; i < n; i += 4u) {
            vec_a[i]     = vec_b[i]     + k * vec_c[i];
            vec_a[i + 1] = vec_b[i + 1] + k * vec_c[i + 1];
            vec_a[i + 2] = vec_b[i + 2] + k * vec_c[i + 2];
            vec_a[i + 3] = vec_b[i + 3] + k * vec_c[i + 3];
        }
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    /* Verification completely outside timed window */
    int ok = 1;
    int32_t last_k = scalar + (int32_t)((rounds - 1u) & 3u);
    for (uint32_t i = 0; i < n; ++i) {
        int32_t expected = vec_b[i] + last_k * vec_c[i];
        if (vec_a[i] != expected) {
            ok = 0;
            break;
        }
    }

    bench_finish(ok, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

#include "bench_common.h"

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 40u
#else
#define FULL_ROUNDS 200u
#endif
#endif

#define MAT_N 64u

static int32_t mat_orig[MAT_N * MAT_N];
static int32_t mat_lu[MAT_N * MAT_N];
static int32_t vec_b[MAT_N];
static int32_t vec_y[MAT_N];
static int32_t vec_x[MAT_N];

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t rounds = simu ? 1u : FULL_ROUNDS;

    /* Pre-ROI: strictly diagonally dominant Q16.16 matrix */
    uint32_t rng = 0x4C553634u;
    for (uint32_t i = 0u; i < MAT_N; ++i) {
        int32_t row_abs = 0;
        for (uint32_t j = 0u; j < MAT_N; ++j) {
            rng = rng * 1664525u + 1013904223u;
            int32_t v = (int32_t)((rng >> 24) & 31u) - 16;
            mat_orig[i * MAT_N + j] = v << 10;
            row_abs += (v < 0 ? -v : v) << 10;
        }
        mat_orig[i * MAT_N + i] = row_abs + (32 << 16);
        vec_b[i] = ((int32_t)(i + 1u) * 17) << 12;
    }

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    for (uint32_t rd = 0u; rd < rounds; ++rd) {
        for (uint32_t i = 0u; i < MAT_N * MAT_N; ++i) mat_lu[i] = mat_orig[i];

        /* 1. Doolittle LU Factorization (Q16.16) */
        for (uint32_t k = 0u; k < MAT_N; ++k) {
            int32_t piv = mat_lu[k * MAT_N + k];
            for (uint32_t i = k + 1u; i < MAT_N; ++i) {
                int32_t lik = (int32_t)(((int64_t)mat_lu[i * MAT_N + k] << 16) / (int64_t)piv);
                mat_lu[i * MAT_N + k] = lik;
                int32_t *row_i = &mat_lu[i * MAT_N];
                const int32_t *row_k = &mat_lu[k * MAT_N];
                for (uint32_t j = k + 1u; j < MAT_N; ++j) {
                    row_i[j] -= (int32_t)(((int64_t)lik * (int64_t)row_k[j]) >> 16);
                }
            }
        }

        /* 2. Forward substitution L * y = b */
        for (uint32_t i = 0u; i < MAT_N; ++i) {
            int64_t sum = (int64_t)vec_b[i] << 16;
            for (uint32_t j = 0u; j < i; ++j) {
                sum -= (int64_t)mat_lu[i * MAT_N + j] * (int64_t)vec_y[j];
            }
            vec_y[i] = (int32_t)(sum >> 16);
        }

        /* 3. Backward substitution U * x = y */
        for (int32_t i = (int32_t)MAT_N - 1; i >= 0; --i) {
            int64_t sum = (int64_t)vec_y[i] << 16;
            for (uint32_t j = (uint32_t)i + 1u; j < MAT_N; ++j) {
                sum -= (int64_t)mat_lu[(uint32_t)i * MAT_N + j] * (int64_t)vec_x[j];
            }
            vec_x[i] = (int32_t)(sum / (int64_t)mat_lu[(uint32_t)i * MAT_N + (uint32_t)i]);
        }
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    /* Verify residual ||A*x - b||_inf */
    int ok = 1;
    for (uint32_t i = 0u; i < MAT_N; ++i) {
        int64_t ax = 0;
        for (uint32_t j = 0u; j < MAT_N; ++j) {
            ax += (int64_t)mat_orig[i * MAT_N + j] * (int64_t)vec_x[j];
        }
        int32_t diff = (int32_t)(ax >> 16) - vec_b[i];
        if (diff < -16384 || diff > 16384) { ok = 0; break; }
    }

    bench_finish(ok, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

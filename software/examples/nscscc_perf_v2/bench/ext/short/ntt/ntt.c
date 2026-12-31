#include "bench_common.h"

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 40u
#else
#define FULL_ROUNDS 180u
#endif
#endif

#define N_NTT 512u
#define Q_MOD 12289u
#define G_PRIM 11u

static uint32_t poly_a[N_NTT];
static uint32_t poly_b[N_NTT];
static uint32_t buf_a[N_NTT];
static uint32_t buf_b[N_NTT];
static uint32_t tw_fwd[N_NTT];
static uint32_t tw_inv[N_NTT];

static uint32_t modpow_u32(uint32_t base, uint32_t exp)
{
    uint32_t res = 1u;
    uint32_t b = base % Q_MOD;
    while (exp > 0u) {
        if (exp & 1u) res = (res * b) % Q_MOD;
        b = (b * b) % Q_MOD;
        exp >>= 1;
    }
    return res;
}

static void ntt_core(uint32_t *a, const uint32_t *tw)
{
    for (uint32_t i = 1u, j = 0u; i < N_NTT; ++i) {
        uint32_t bit = N_NTT >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            uint32_t tmp = a[i]; a[i] = a[j]; a[j] = tmp;
        }
    }
    for (uint32_t len = 2u; len <= N_NTT; len <<= 1) {
        uint32_t half = len >> 1;
        uint32_t step = N_NTT / len;
        for (uint32_t i = 0u; i < N_NTT; i += len) {
            for (uint32_t j = 0u; j < half; ++j) {
                uint32_t w = tw[j * step];
                uint32_t u = a[i + j];
                uint32_t v = (a[i + j + half] * w) % Q_MOD;
                uint32_t s = u + v;
                a[i + j] = (s >= Q_MOD) ? (s - Q_MOD) : s;
                a[i + j + half] = (u >= v) ? (u - v) : (u + Q_MOD - v);
            }
        }
    }
}

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t rounds = simu ? 1u : FULL_ROUNDS;

    /* Pre-ROI: twiddle factors + deterministic input polynomials */
    uint32_t omega = modpow_u32(G_PRIM, (Q_MOD - 1u) / N_NTT);
    uint32_t omega_inv = modpow_u32(omega, Q_MOD - 2u);
    uint32_t n_inv = modpow_u32(N_NTT, Q_MOD - 2u);
    tw_fwd[0] = 1u;
    tw_inv[0] = 1u;
    for (uint32_t i = 1u; i < N_NTT; ++i) {
        tw_fwd[i] = (tw_fwd[i - 1u] * omega) % Q_MOD;
        tw_inv[i] = (tw_inv[i - 1u] * omega_inv) % Q_MOD;
    }

    uint32_t rng = 0x4E545431u;
    for (uint32_t i = 0u; i < N_NTT; ++i) {
        rng = rng * 1664525u + 1013904223u;
        poly_a[i] = (rng >> 16) % Q_MOD;
        rng = rng * 1664525u + 1013904223u;
        poly_b[i] = (rng >> 16) % Q_MOD;
    }

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    for (uint32_t rd = 0u; rd < rounds; ++rd) {
        for (uint32_t i = 0u; i < N_NTT; ++i) {
            buf_a[i] = poly_a[i];
            buf_b[i] = poly_b[i];
        }
        ntt_core(buf_a, tw_fwd);
        ntt_core(buf_b, tw_fwd);
        for (uint32_t i = 0u; i < N_NTT; ++i) {
            buf_a[i] = (buf_a[i] * buf_b[i]) % Q_MOD;
        }
        ntt_core(buf_a, tw_inv);
        for (uint32_t i = 0u; i < N_NTT; ++i) {
            buf_a[i] = (buf_a[i] * n_inv) % Q_MOD;
        }
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    /* Exact schoolbook cyclic convolution check on sampled indices */
    int ok = 1;
    for (uint32_t k = 0u; k < N_NTT; k += 29u) {
        uint32_t ref = 0u;
        for (uint32_t i = 0u; i < N_NTT; ++i) {
            uint32_t j = (k + N_NTT - i) & (N_NTT - 1u);
            ref = (ref + poly_a[i] * poly_b[j]) % Q_MOD;
        }
        if (buf_a[k] != ref) { ok = 0; break; }
    }

    bench_finish(ok, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

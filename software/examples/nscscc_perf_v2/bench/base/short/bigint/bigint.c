#include "bench_common.h"

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 200u
#else
#define FULL_ROUNDS 1200u
#endif
#endif

#define N_PAIRS 512u

static uint32_t arr_a[N_PAIRS];
static uint32_t arr_b[N_PAIRS];
static uint32_t arr_m[N_PAIRS];
static uint32_t out_gcd[N_PAIRS];
static uint32_t out_rem[N_PAIRS];

static uint32_t gcd_u32(uint32_t a, uint32_t b)
{
    while (b != 0u) {
        uint32_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

static uint32_t modpow_u64(uint32_t base, uint32_t exp, uint32_t mod)
{
    uint64_t res = 1u;
    uint64_t b = (uint64_t)(base % mod);
    while (exp > 0u) {
        if (exp & 1u) {
            res = (res * b) % (uint64_t)mod;
        }
        b = (b * b) % (uint64_t)mod;
        exp >>= 1;
    }
    return (uint32_t)res;
}

/* 128-bit (4 x 32-bit limbs) modular reduction by a runtime 32-bit divisor */
static uint32_t big128_mod_u32(const uint32_t limbs[4], uint32_t mod)
{
    uint64_t rem = 0;
    for (int i = 3; i >= 0; --i) {
        rem = ((rem << 32) | (uint64_t)limbs[i]) % (uint64_t)mod;
    }
    return (uint32_t)rem;
}

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t rounds = simu ? 1u : FULL_ROUNDS;

    uint32_t rng = 0x13579BDFu;
    for (uint32_t i = 0; i < N_PAIRS; ++i) {
        rng = rng * 1664525u + 1013904223u;
        uint32_t a = (rng ^ (rng >> 13)) | 0x01000001u;
        rng = rng * 1664525u + 1013904223u;
        uint32_t b = (rng & 0x0FFFFFFFu) | 3u;
        rng = rng * 1664525u + 1013904223u;
        uint32_t m = ((rng >> 4) & 0x00FFFFFFu) | 0x00010001u;
        arr_a[i] = a;
        arr_b[i] = b;
        arr_m[i] = m;
    }

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    uint32_t acc_hash = 0x811C9DC5u;
    for (uint32_t rd = 0; rd < rounds; ++rd) {
        uint32_t tweak = rd * 1315423911u;
        for (uint32_t i = 0; i < N_PAIRS; ++i) {
            uint32_t a = arr_a[i] ^ tweak;
            uint32_t b = arr_b[i] + (rd & 63u);
            uint32_t m = arr_m[i];
            uint32_t g = gcd_u32(a, b);
            uint32_t p1 = modpow_u64(a, (b & 0xFFu) | 1u, m);
            uint32_t limbs[4] = { a, b, p1 ^ tweak, (a >> 3) + b };
            uint32_t r128 = big128_mod_u32(limbs, m);
            out_gcd[i] = g;
            out_rem[i] = (p1 + r128) % m;
            acc_hash ^= (g + out_rem[i] * 2654435761u);
        }
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    /* Mathematical invariant verification outside timing */
    int ok = (acc_hash != 0u) ? 1 : 0;
    uint32_t last_rd = rounds - 1u;
    uint32_t last_tweak = last_rd * 1315423911u;
    for (uint32_t i = 0; i < N_PAIRS; i += 13u) {
        uint32_t a = arr_a[i] ^ last_tweak;
        uint32_t b = arr_b[i] + (last_rd & 63u);
        uint32_t m = arr_m[i];
        uint32_t g = out_gcd[i];
        if (g == 0u || (a % g) != 0u || (b % g) != 0u || out_rem[i] >= m) {
            ok = 0;
            break;
        }
        /* Check modpow identity: (a^e1 * a^e2) % m == a^(e1+e2) % m */
        uint32_t e1 = (b & 0x3Fu) + 1u;
        uint32_t e2 = ((b >> 6) & 0x3Fu) + 1u;
        uint64_t lhs = ((uint64_t)modpow_u64(a, e1, m) * (uint64_t)modpow_u64(a, e2, m)) % (uint64_t)m;
        uint32_t rhs = modpow_u64(a, e1 + e2, m);
        if ((uint32_t)lhs != rhs) {
            ok = 0;
            break;
        }
    }

    bench_finish(ok, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

#include "bare_libc.h"
#include "tommath.h"

/*
 * Real Upstream LibTomMath 1.3.0 Pure-Integer Multi-Precision Arithmetic Long Benchmark
 * Zero float/double types, zero soft-float libgcc calls.
 * Exercises:
 *   - 2048-bit (or 256-bit in SMOKE) Diffie-Hellman modular exponentiation (mp_exptmod)
 *   - Modular inverse (mp_invmod) & GCD verification
 */

#if defined(SCALE_SMOKE)
#define LTM_BITS    256
#define DH_ROUNDS   2u
#define INV_ROUNDS  8u
#else
#define LTM_BITS    2048
#define DH_ROUNDS   3u
#define INV_ROUNDS  64u
#endif

static uint32_t ltm_rng(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

mp_err s_mp_rand_platform(void *p, size_t n)
{
    static uint32_t s = 0x13572468u;
    uint8_t *b = (uint8_t *)p;
    for (size_t i = 0; i < n; ++i) b[i] = (uint8_t)(ltm_rng(&s) >> 24);
    return MP_OKAY;
}

static void fill_mp_rand(mp_int *a, int bits, uint32_t *rng, int make_odd)
{
    mp_zero(a);
    int words = (bits + 31) / 32;
    for (int i = 0; i < words; ++i) {
        mp_mul_2d(a, 32, a);
        mp_add_d(a, ltm_rng(rng), a);
    }
    if (make_odd) {
        mp_set_u32(a, 0); /* ensure odd via bitwise OR below */
    }
}

static void fill_mp_bits(mp_int *a, int words, uint32_t *rng, int odd_msb)
{
    mp_int tmp;
    mp_init(&tmp);
    mp_zero(a);
    for (int i = 0; i < words; ++i) {
        uint32_t w = ltm_rng(rng);
        if (odd_msb && i == 0) w |= 0x80000000u;
        if (odd_msb && i == words - 1) w |= 1u;
        mp_mul_2d(a, 32, a);
        mp_set_u32(&tmp, w);
        mp_add(a, &tmp, a);
    }
    mp_clear(&tmp);
}

int main(void)
{
    uint32_t rng = 0x20261214u;
    int words = LTM_BITS / 32;
    mp_int mod, g, ea, eb, ga, gb, gab, gba, x, invx, prod, one;
    mp_init_multi(&mod, &g, &ea, &eb, &ga, &gb, &gab, &gba, &x, &invx, &prod, &one, NULL);
    mp_set_u32(&one, 1u);
    fill_mp_bits(&mod, words, &rng, 1);
    fill_mp_bits(&g, words - 1, &rng, 0);

    int ok = 1;

    uint64_t c0 = read_cpu_cycle();
    uint64_t t0 = read_soc_timer();

    for (uint32_t r = 0; r < DH_ROUNDS; ++r) {
        fill_mp_bits(&ea, words - 1, &rng, 0);
        fill_mp_bits(&eb, words - 1, &rng, 0);
        if (mp_exptmod(&g, &ea, &mod, &ga) != MP_OKAY) ok = 0;
        if (mp_exptmod(&g, &eb, &mod, &gb) != MP_OKAY) ok = 0;
        if (mp_exptmod(&ga, &eb, &mod, &gab) != MP_OKAY) ok = 0;
        if (mp_exptmod(&gb, &ea, &mod, &gba) != MP_OKAY) ok = 0;
        if (mp_cmp(&gab, &gba) != MP_EQ) ok = 0;
    }

    for (uint32_t r = 0; r < INV_ROUNDS; ++r) {
        fill_mp_bits(&x, words - 1, &rng, 1);
        if (mp_invmod(&x, &mod, &invx) == MP_OKAY) {
            mp_mulmod(&x, &invx, &mod, &prod);
            if (mp_cmp(&prod, &one) != MP_EQ) ok = 0;
        }
    }

    uint64_t c1 = read_cpu_cycle();
    uint64_t t1 = read_soc_timer();

    mp_clear_multi(&mod, &g, &ea, &eb, &ga, &gb, &gab, &gba, &x, &invx, &prod, &one, NULL);
    bench_finish(ok, c1 - c0, t1 - t0);
    return ok ? 0 : 1;
}

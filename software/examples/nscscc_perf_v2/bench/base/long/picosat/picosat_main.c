#include "bare_libc.h"
#include "picosat.h"

#if defined(SCALE_SMOKE)
#define N_VARS    180u
#define N_CLAUSES 765u
#elif defined(SCALE_MED)
#define N_VARS    240u
#define N_CLAUSES 1020u
#else
#define N_VARS    256u
#define N_CLAUSES 1088u
#endif

static uint32_t rng_next(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

int main(void)
{
    uint8_t *planted = (uint8_t *)malloc(N_VARS + 1u);
    int32_t *clauses = (int32_t *)malloc(N_CLAUSES * 3u * sizeof(int32_t));
    if (!planted || !clauses) {
        bench_finish(0, 0, 0);
        return 1;
    }

    uint32_t rng = 0x51A7C0DEu;
    for (uint32_t v = 1; v <= N_VARS; ++v) {
        planted[v] = (uint8_t)(rng_next(&rng) & 1u);
    }

    /* Barthel-style unbiased planted 3-SAT (ratio 4.25): p1=3/4, p3=1/4 -> zero polarity bias */
    for (uint32_t c = 0; c < N_CLAUSES; ++c) {
        uint32_t v[3];
        v[0] = 1u + (rng_next(&rng) % N_VARS);
        do { v[1] = 1u + (rng_next(&rng) % N_VARS); } while (v[1] == v[0]);
        do { v[2] = 1u + (rng_next(&rng) % N_VARS); } while (v[2] == v[0] || v[2] == v[1]);

        uint32_t target_sat = ((rng_next(&rng) & 3u) == 0u) ? 3u : 1u;
        uint32_t true_pos = rng_next(&rng) % 3u;

        for (uint32_t k = 0; k < 3u; ++k) {
            uint8_t want_true = (target_sat == 3u) ? 1u : (k == true_pos ? 1u : 0u);
            uint8_t pos_sign = want_true ? planted[v[k]] : (uint8_t)(1u - planted[v[k]]);
            clauses[c * 3u + k] = pos_sign ? (int32_t)v[k] : -(int32_t)v[k];
        }
    }

    PicoSAT *ps = picosat_init();
    if (!ps) {
        bench_finish(0, 0, 0);
        return 1;
    }
    for (uint32_t c = 0; c < N_CLAUSES; ++c) {
        picosat_add(ps, clauses[c * 3u + 0u]);
        picosat_add(ps, clauses[c * 3u + 1u]);
        picosat_add(ps, clauses[c * 3u + 2u]);
        picosat_add(ps, 0);
    }

    SOC_TIMER_LO = 0;
    uint64_t t0 = read_soc_timer();
    uint64_t c0 = read_cpu_cycle();

    int res = picosat_sat(ps, -1);

    uint64_t c1 = read_cpu_cycle();
    uint64_t t1 = read_soc_timer();

    int ok = (res == PICOSAT_SATISFIABLE);
    if (ok) {
        for (uint32_t c = 0; c < N_CLAUSES; ++c) {
            int sat_c = 0;
            for (uint32_t k = 0; k < 3u; ++k) {
                if (picosat_deref(ps, clauses[c * 3u + k]) == 1) {
                    sat_c = 1;
                    break;
                }
            }
            if (!sat_c) {
                ok = 0;
                break;
            }
        }
    }

    picosat_reset(ps);
    free(clauses);
    free(planted);

    bench_finish(ok, c1 - c0, t1 - t0);
    return ok ? 0 : 1;
}

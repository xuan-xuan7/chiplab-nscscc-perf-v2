#include <stdint.h>
#include "bench_common.h"
#include "support.h"

#ifndef BENCH_CALIB_ROUNDS
#define BENCH_CALIB_ROUNDS 5u
#endif

#ifndef BENCH_SHORT_ROUNDS
#define BENCH_SHORT_ROUNDS 1u
#endif

void initialise_board(void) {}
void start_trigger(void) {}
void stop_trigger(void) {}

int main(void) {
    uint32_t rounds = (SIMU_FLAG_REG != 0u) ? BENCH_SHORT_ROUNDS : BENCH_CALIB_ROUNDS;

    initialise_benchmark();

    SOC_TIMER_LO = 0u;
    uint64_t t0 = read_soc_timer();
    uint64_t c0 = read_cpu_cycle();

    int ok = 1;
    volatile int res = 0;
    for (uint32_t r = 0; r < rounds; ++r) {
        initialise_benchmark();
        res = benchmark();
        if (!verify_benchmark(res)) {
            ok = 0;
        }
    }

    uint64_t c1 = read_cpu_cycle();
    uint64_t t1 = read_soc_timer();

    bench_finish(ok ? 1 : 0, c1 - c0, t1 - t0);
    return 0;
}

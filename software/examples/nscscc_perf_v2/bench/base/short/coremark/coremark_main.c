#include "bench_common.h"

extern int core_mark(int seed1, int seed2, int seed3, int iters, int execs, int ctxs, int blksize);

#ifndef COREMARK_ITERS
#ifdef CALIB_MODE
#define COREMARK_ITERS 200u
#else
#define COREMARK_ITERS 300u
#endif
#endif

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t iters = simu ? 10u : COREMARK_ITERS;

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    int err = core_mark(0, 0, 0x66, (int)iters, 7, 1, 2000);

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    bench_finish(err == 0, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

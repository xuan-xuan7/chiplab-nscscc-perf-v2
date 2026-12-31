#include "coremark.h"
#include "bench_common.h"

#if (SEED_METHOD == SEED_VOLATILE)
volatile ee_s32 seed1_volatile = 0x0;
volatile ee_s32 seed2_volatile = 0x0;
volatile ee_s32 seed3_volatile = 0x66;
volatile ee_s32 seed4_volatile = ITERATIONS;
volatile ee_s32 seed5_volatile = 0;
#endif

ee_u32 default_num_contexts = 1;

static uint32_t cm_start_lo = 0;

void *portable_malloc(size_t size) { (void)size; return NULL; }
void portable_free(void *p) { (void)p; }

void start_time(void) {
    cm_start_lo = (uint32_t)read_cpu_cycle();
}

void stop_time(void) {
    /* Timing handled in coremark_main.c with full 64-bit counters */
}

CORE_TICKS get_time(void) {
    return (CORE_TICKS)((uint32_t)read_cpu_cycle() - cm_start_lo);
}

secs_ret time_in_secs(CORE_TICKS ticks) {
    return (secs_ret)(ticks / 32727273u);
}

void portable_init(core_portable *p, int *argc, char *argv[]) {
    (void)argc;
    (void)argv;
    p->portable_id = 1;
}

void portable_fini(core_portable *p) {
    p->portable_id = 0;
}

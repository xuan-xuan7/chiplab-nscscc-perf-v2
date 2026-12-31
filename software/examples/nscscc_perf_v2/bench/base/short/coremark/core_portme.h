#ifndef CORE_PORTME_H
#define CORE_PORTME_H

#include <stddef.h>
#include <stdint.h>

#define HAS_FLOAT 0
#define HAS_TIME_H 0
#define USE_CLOCK 0
#define HAS_STDIO 0
#define HAS_PRINTF 0
#define MEM_LOCATION "STATIC"
#define COMPILER_VERSION "LA32R-GCC"
#define COMPILER_FLAGS "-O2"

typedef uint32_t CORE_TICKS;
typedef signed short ee_s16;
typedef unsigned short ee_u16;
typedef signed int ee_s32;
typedef double ee_f32;
typedef unsigned char ee_u8;
typedef unsigned int ee_u32;
typedef ee_u32 ee_ptr_int;
typedef size_t ee_size_t;

#define align_mem(x) (void *)(4 + (((ee_ptr_int)(x) - 1) & ~3))
#define CORETIMETYPE ee_u32
#define SEED_METHOD SEED_ARG
#define MEM_METHOD MEM_STATIC
#define MULTITHREAD 1
extern ee_u32 default_num_contexts;
#define MAIN_HAS_NOARGC 0
#define MAIN_HAS_NORETURN 0

#ifndef ITERATIONS
#define ITERATIONS 200
#endif

typedef struct CORE_PORTABLE_S {
    ee_u8 portable_id;
} core_portable;

void portable_init(core_portable *p, int *argc, char *argv[]);
void portable_fini(core_portable *p);

#define ee_printf(...) do {} while (0)
#define VALIDATION_RUN 1
#define PERFORMANCE_RUN 0
#define PROFILE_RUN 0

#endif

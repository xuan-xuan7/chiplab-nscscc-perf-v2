#include "bare_libc.h"
#include "libtcc.h"

#if defined(SCALE_SMOKE)
#define TCC_N_FUNCS 40
#elif defined(SCALE_MED)
#define TCC_N_FUNCS 200
#else
#define TCC_N_FUNCS 18000
#endif

static char *build_c_source(int n_funcs, size_t *out_len)
{
    size_t cap = (size_t)n_funcs * 520u + 2048u;
    char *buf = (char *)malloc(cap);
    if (!buf) return NULL;
    size_t pos = 0;

    pos += (size_t)snprintf(buf + pos, cap - pos,
        "typedef struct { int a; int b; unsigned int h; } Rec;\n"
        "static int g_tbl[64];\n"
    );

    for (int i = 0; i < n_funcs; ++i) {
        pos += (size_t)snprintf(buf + pos, cap - pos,
            "int fn_%d(Rec *r, int n) {\n"
            "  int acc = %d;\n"
            "  for (int k = 0; k < n; ++k) {\n"
            "    int x = (r->a + k * %d) ^ (r->b >> %d);\n"
            "    switch ((x + k) & 3) {\n"
            "      case 0: acc += x * 3 + 7; break;\n"
            "      case 1: acc ^= (x << 2) - k; break;\n"
            "      case 2: acc -= (x & 255) * %d; break;\n"
            "      default: acc += g_tbl[k & 63] ^ x; break;\n"
            "    }\n"
            "  }\n"
            "  r->h = (unsigned int)(acc ^ r->a);\n"
            "  return acc;\n"
            "}\n",
            i, (i * 17 + 5) & 1023, (i & 7) + 1, (i & 3) + 1, (i % 13) + 2
        );
    }

    pos += (size_t)snprintf(buf + pos, cap - pos,
        "int main_entry(int x) {\n"
        "  Rec r; r.a = x; r.b = x * 3 + 1; r.h = 0;\n"
        "  int s = 0;\n"
        "  s += fn_0(&r, 8);\n"
        "  s += fn_%d(&r, 8);\n"
        "  return s;\n"
        "}\n",
        n_funcs - 1
    );
    *out_len = pos;
    return buf;
}

int main(void)
{
    size_t src_len = 0;
    char *c_src = build_c_source(TCC_N_FUNCS, &src_len);
    if (!c_src) {
        bench_finish(0, 0, 0);
        return 1;
    }

    int ok = 1;

    SOC_TIMER_LO = 0;
    uint64_t t0 = read_soc_timer();
    uint64_t c0 = read_cpu_cycle();

    TCCState *s = tcc_new();
    if (!s) {
        ok = 0;
    } else {
        tcc_set_options(s, "-nostdlib");
        tcc_set_output_type(s, TCC_OUTPUT_OBJ);
        if (tcc_compile_string(s, c_src) != 0) {
            ok = 0;
        }
        tcc_delete(s);
    }

    uint64_t c1 = read_cpu_cycle();
    uint64_t t1 = read_soc_timer();

    free(c_src);

    bench_finish(ok, c1 - c0, t1 - t0);
    return ok ? 0 : 1;
}

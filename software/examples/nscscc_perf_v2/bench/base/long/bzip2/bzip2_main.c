#include "bare_libc.h"
#include "bzlib.h"

#if defined(SCALE_SMOKE)
#define DATA_LEN (256u * 1024u)
#elif defined(SCALE_MED)
#define DATA_LEN (1024u * 1024u)
#else
#define DATA_LEN (1792u * 1024u)
#endif

static void fill_heterogeneous_corpus(uint8_t *buf, uint32_t len)
{
    static const char *const snippets[4] = {
        "static inline uint32_t step_hash(uint32_t x, uint32_t y) { return (x * 2654435761u) ^ (y + 0x9e3779b9u); }\n",
        "2026-12-09T17:30:00Z INFO cpu_eval node=la32r-core tier=5 dcache_miss=142 ipc=1.84 status=OK\n",
        "SELECT t1.id, t2.val, COUNT(*) FROM items t1 JOIN logs t2 ON t1.id = t2.item_id GROUP BY t1.cat;\n",
        "for (int i = 0; i < n; ++i) { sum += arr[idx[i]] * weight[i & 15]; if (sum > limit) break; }\n",
    };
    uint32_t rng = 0x20261209u;
    uint32_t pos = 0;
    uint32_t blk = 0;
    while (pos < len) {
        uint32_t mode = blk & 3u;
        uint32_t seg_end = pos + 4096u;
        if (seg_end > len) seg_end = len;
        if (mode < 2u) {
            const char *s = snippets[(blk + mode) & 3u];
            uint32_t slen = (uint32_t)strlen(s);
            uint32_t off = (blk * 7u) % slen;
            while (pos < seg_end) {
                buf[pos++] = (uint8_t)s[off++];
                if (off >= slen) {
                    off = 0;
                    rng = rng * 1664525u + 1013904223u;
                    if ((rng & 7u) == 0u && pos + 8u < seg_end) {
                        buf[pos++] = (uint8_t)('0' + ((rng >> 8) % 10u));
                        buf[pos++] = ' ';
                    }
                }
            }
        } else if (mode == 2u) {
            uint8_t base = (uint8_t)(blk * 19u);
            while (pos < seg_end) {
                rng = rng * 1664525u + 1013904223u;
                buf[pos++] = (uint8_t)(base + (rng >> 28));
            }
        } else {
            while (pos < seg_end) {
                rng = rng * 1664525u + 1013904223u;
                buf[pos++] = (uint8_t)(rng >> 24);
            }
        }
        ++blk;
    }
}

void bz_internal_error(int errcode)
{
    (void)errcode;
    abort();
}

int main(void)
{
    uint32_t comp_cap = DATA_LEN + (DATA_LEN >> 5) + 4096u;
    uint8_t *src = (uint8_t *)malloc(DATA_LEN);
    uint8_t *comp = (uint8_t *)malloc(comp_cap);
    uint8_t *decomp = (uint8_t *)malloc(DATA_LEN);
    if (!src || !comp || !decomp) {
        bench_finish(0, 0, 0);
        return 1;
    }

    fill_heterogeneous_corpus(src, DATA_LEN);
    uint32_t orig_crc = crc32_bitwise(src, DATA_LEN);

    unsigned int comp_len = comp_cap;
    unsigned int decomp_len = DATA_LEN;

    SOC_TIMER_LO = 0;
    uint64_t t0 = read_soc_timer();
    uint64_t c0 = read_cpu_cycle();

    int rc1 = BZ2_bzBuffToBuffCompress((char *)comp, &comp_len, (char *)src, DATA_LEN, 9, 0, 30);
    int rc2 = BZ2_bzBuffToBuffDecompress((char *)decomp, &decomp_len, (char *)comp, comp_len, 0, 0);

    uint64_t c1 = read_cpu_cycle();
    uint64_t t1 = read_soc_timer();

    int ok = (rc1 == BZ_OK) && (rc2 == BZ_OK) && (decomp_len == DATA_LEN) &&
             (memcmp(src, decomp, DATA_LEN) == 0) &&
             (crc32_bitwise(decomp, decomp_len) == orig_crc);

    free(decomp);
    free(comp);
    free(src);

    bench_finish(ok, c1 - c0, t1 - t0);
    return ok ? 0 : 1;
}

#include <stdint.h>
#include "bench_common.h"

#define SHORT_SIZE  (64u * 1024u)
#define FULL_SIZE   (512u * 1024u)
#define HASH_BITS   13u
#define HASH_SIZE   (1u << HASH_BITS)
#define HASH_MASK   (HASH_SIZE - 1u)
#define WIN_SIZE    4096u
#define WIN_MASK    (WIN_SIZE - 1u)
#define MAX_CHAIN   16u
#define MIN_MATCH   3u
#define MAX_MATCH   18u

static uint8_t src_buf[FULL_SIZE];
static uint8_t comp_buf[FULL_SIZE + (FULL_SIZE >> 3) + 64u];
static uint8_t decomp_buf[FULL_SIZE];
static int32_t hash_head[HASH_SIZE];
static int32_t hash_prev[WIN_SIZE];

static uint32_t crc32_buf(const uint8_t *buf, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < len; ++i) {
        crc ^= buf[i];
        for (int b = 0; b < 8; ++b) {
            uint32_t mask = -(crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

static void init_dataset(uint32_t len, uint32_t seed)
{
    static const char header[] = "NSCSCC-TELEMETRY-REC:";
    uint32_t s = seed;
    for (uint32_t i = 0; i < len; ++i) {
        uint32_t blk = i & 63u;
        if (blk < 21u) {
            src_buf[i] = (uint8_t)header[blk];
        } else if (blk < 40u) {
            src_buf[i] = (uint8_t)('0' + ((i >> 6) + blk) % 10u);
        } else {
            s = s * 1664525u + 1013904223u;
            src_buf[i] = (uint8_t)(s >> 24);
        }
    }
}

static inline uint32_t hash3(const uint8_t *p)
{
    uint32_t v = ((uint32_t)p[0] << 10) ^ ((uint32_t)p[1] << 5) ^ (uint32_t)p[2];
    return (v * 2654435761u) >> (32u - HASH_BITS);
}

/* Format: token stream with 1-byte tag:
 * bit7 == 0: literal run of (tag + 1) bytes (1..128)
 * bit7 == 1: match of length ((tag >> 4) & 7) + 3? Wait:
 *   Use 2-byte match: [0x80 | (len - MIN_MATCH) | ((dist_hi) << 4)]?
 *   Simpler & exact:
 *   tag[7] == 0: literal run, count = (tag & 0x7F) + 1 (1..128 bytes)
 *   tag[7] == 1: match, len = (tag & 0x0F) + MIN_MATCH (3..18),
 *                dist_hi = (tag >> 4) & 0x07 (0..7), followed by dist_lo (0..255) -> dist in 1..2048
 */
static uint32_t lz_compress(const uint8_t *in, uint32_t len, uint8_t *out)
{
    for (uint32_t i = 0; i < HASH_SIZE; ++i) hash_head[i] = -1;
    for (uint32_t i = 0; i < WIN_SIZE; ++i) hash_prev[i] = -1;

    uint32_t pos = 0, out_pos = 0;
    uint32_t lit_start = 0, lit_len = 0;

    while (pos < len) {
        uint32_t best_len = 0;
        uint32_t best_dist = 0;

        if (pos + MIN_MATCH <= len) {
            uint32_t h = hash3(&in[pos]);
            int32_t cur = hash_head[h];
            uint32_t steps = 0;
            while (cur >= 0 && steps < MAX_CHAIN) {
                uint32_t dist = pos - (uint32_t)cur;
                if (dist == 0 || dist > 2048u) break;
                if (in[cur + best_len] == in[pos + best_len]) {
                    uint32_t m = 0;
                    uint32_t max_m = len - pos;
                    if (max_m > MAX_MATCH) max_m = MAX_MATCH;
                    while (m < max_m && in[cur + m] == in[pos + m]) {
                        ++m;
                    }
                    if (m >= MIN_MATCH && m > best_len) {
                        best_len = m;
                        best_dist = dist;
                        if (m == MAX_MATCH) break;
                    }
                }
                cur = hash_prev[(uint32_t)cur & WIN_MASK];
                ++steps;
            }
            hash_prev[pos & WIN_MASK] = hash_head[h];
            hash_head[h] = (int32_t)pos;
        }

        if (best_len >= MIN_MATCH) {
            if (lit_len > 0) {
                out[out_pos++] = (uint8_t)(lit_len - 1u);
                for (uint32_t k = 0; k < lit_len; ++k) {
                    out[out_pos++] = in[lit_start + k];
                }
                lit_len = 0;
            }
            uint32_t d = best_dist - 1u;
            uint8_t tag = (uint8_t)(0x80u | (((d >> 8) & 0x07u) << 4) | ((best_len - MIN_MATCH) & 0x0Fu));
            out[out_pos++] = tag;
            out[out_pos++] = (uint8_t)(d & 0xFFu);

            for (uint32_t k = 1; k < best_len; ++k) {
                uint32_t p2 = pos + k;
                if (p2 + MIN_MATCH <= len) {
                    uint32_t h2 = hash3(&in[p2]);
                    hash_prev[p2 & WIN_MASK] = hash_head[h2];
                    hash_head[h2] = (int32_t)p2;
                }
            }
            pos += best_len;
            lit_start = pos;
        } else {
            if (lit_len == 0) lit_start = pos;
            ++lit_len;
            ++pos;
            if (lit_len == 128u) {
                out[out_pos++] = 127u;
                for (uint32_t k = 0; k < 128u; ++k) {
                    out[out_pos++] = in[lit_start + k];
                }
                lit_len = 0;
                lit_start = pos;
            }
        }
    }

    if (lit_len > 0) {
        out[out_pos++] = (uint8_t)(lit_len - 1u);
        for (uint32_t k = 0; k < lit_len; ++k) {
            out[out_pos++] = in[lit_start + k];
        }
    }
    return out_pos;
}

static uint32_t lz_decompress(const uint8_t *in, uint32_t comp_len, uint8_t *out, uint32_t max_out)
{
    uint32_t ip = 0, op = 0;
    while (ip < comp_len) {
        uint8_t tag = in[ip++];
        if ((tag & 0x80u) == 0u) {
            uint32_t lit_len = (uint32_t)(tag & 0x7Fu) + 1u;
            if (ip + lit_len > comp_len || op + lit_len > max_out) return 0;
            for (uint32_t k = 0; k < lit_len; ++k) {
                out[op++] = in[ip++];
            }
        } else {
            if (ip >= comp_len) return 0;
            uint8_t d_lo = in[ip++];
            uint32_t mlen = (uint32_t)(tag & 0x0Fu) + MIN_MATCH;
            uint32_t dist = ((((uint32_t)tag >> 4) & 0x07u) << 8) | (uint32_t)d_lo;
            dist += 1u;
            if (dist > op || op + mlen > max_out) return 0;
            for (uint32_t k = 0; k < mlen; ++k) {
                out[op] = out[op - dist];
                ++op;
            }
        }
    }
    return op;
}

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 4u
#else
#define FULL_ROUNDS 6u
#endif
#endif

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t buf_len = simu ? SHORT_SIZE : FULL_SIZE;
    uint32_t rounds  = simu ? 1u : FULL_ROUNDS;

    init_dataset(buf_len, 0x20261125u);
    uint32_t ref_crc = crc32_buf(src_buf, buf_len);

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    int err = 0;
    for (uint32_t r = 0; r < rounds; ++r) {
        uint32_t clen = lz_compress(src_buf, buf_len, comp_buf);
        uint32_t dlen = lz_decompress(comp_buf, clen, decomp_buf, buf_len);
        if (dlen != buf_len || clen >= buf_len) {
            err = 1;
            break;
        }
        uint32_t got_crc = crc32_buf(decomp_buf, dlen);
        if (got_crc != ref_crc) {
            err = 2;
            break;
        }
        /* Mutate 1 byte deterministically per round if multi-round */
        if (rounds > 1u) {
            src_buf[(r * 997u) % buf_len] ^= (uint8_t)(r + 1u);
            ref_crc = crc32_buf(src_buf, buf_len);
        }
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    bench_finish(err == 0, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

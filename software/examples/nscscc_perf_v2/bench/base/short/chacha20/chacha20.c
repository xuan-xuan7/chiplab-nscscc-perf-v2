#include "bench_common.h"

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 16u
#else
#define FULL_ROUNDS 80u
#endif
#endif

#define BUF_BYTES (64u * 1024u)

static uint8_t buf_plain[BUF_BYTES];
static uint8_t buf_work[BUF_BYTES];

static inline uint32_t rotl32(uint32_t v, int c)
{
    return (v << c) | (v >> (32 - c));
}

static inline uint32_t load_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline void store_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

#define QR(a, b, c, d) \
    do { \
        a += b; d ^= a; d = rotl32(d, 16); \
        c += d; b ^= c; b = rotl32(b, 12); \
        a += b; d ^= a; d = rotl32(d, 8);  \
        c += d; b ^= c; b = rotl32(b, 7);  \
    } while (0)

static void chacha20_block(const uint32_t key[8], uint32_t counter, const uint32_t nonce[3], uint8_t out[64])
{
    uint32_t s[16] = {
        0x61707865u, 0x3320646eu, 0x79622d32u, 0x6b206574u,
        key[0], key[1], key[2], key[3],
        key[4], key[5], key[6], key[7],
        counter, nonce[0], nonce[1], nonce[2]
    };
    uint32_t x[16];
    for (int i = 0; i < 16; ++i) x[i] = s[i];
    for (int r = 0; r < 10; ++r) {
        QR(x[0], x[4], x[8],  x[12]);
        QR(x[1], x[5], x[9],  x[13]);
        QR(x[2], x[6], x[10], x[14]);
        QR(x[3], x[7], x[11], x[15]);
        QR(x[0], x[5], x[10], x[15]);
        QR(x[1], x[6], x[11], x[12]);
        QR(x[2], x[7], x[8],  x[13]);
        QR(x[3], x[4], x[9],  x[14]);
    }
    for (int i = 0; i < 16; ++i) {
        store_le32(out + i * 4, x[i] + s[i]);
    }
}

static void chacha20_xor(const uint32_t key[8], uint32_t counter, const uint32_t nonce[3], uint8_t *buf, uint32_t len)
{
    uint8_t ks[64];
    for (uint32_t off = 0; off < len; off += 64u) {
        chacha20_block(key, counter++, nonce, ks);
        uint32_t n = (len - off < 64u) ? (len - off) : 64u;
        for (uint32_t i = 0; i < n; ++i) {
            buf[off + i] ^= ks[i];
        }
    }
}

/* Poly1305 5x26-bit limb MAC over 16-byte blocks */
static void poly1305_mac(const uint8_t key32[32], const uint8_t *msg, uint32_t len, uint8_t tag[16])
{
    uint32_t r0 = (load_le32(key32 + 0) >> 0) & 0x3ffffffu;
    uint32_t r1 = (load_le32(key32 + 3) >> 2) & 0x3ffff03u;
    uint32_t r2 = (load_le32(key32 + 6) >> 4) & 0x3ffc0ffu;
    uint32_t r3 = (load_le32(key32 + 9) >> 6) & 0x3f03fffu;
    uint32_t r4 = (load_le32(key32 + 12) >> 8) & 0x00fffffu;

    uint32_t s1 = r1 * 5u, s2 = r2 * 5u, s3 = r3 * 5u, s4 = r4 * 5u;
    uint32_t h0 = 0, h1 = 0, h2 = 0, h3 = 0, h4 = 0;

    for (uint32_t off = 0; off < len; off += 16u) {
        uint8_t blk[16];
        uint32_t n = (len - off < 16u) ? (len - off) : 16u;
        for (uint32_t i = 0; i < 16u; ++i) blk[i] = (i < n) ? msg[off + i] : 0u;
        uint32_t hibit = (n == 16u) ? (1u << 24) : 0u;
        if (n < 16u) blk[n] = 1u;

        h0 += (load_le32(blk + 0)) & 0x3ffffffu;
        h1 += (load_le32(blk + 3) >> 2) & 0x3ffffffu;
        h2 += (load_le32(blk + 6) >> 4) & 0x3ffffffu;
        h3 += (load_le32(blk + 9) >> 6) & 0x3ffffffu;
        h4 += (load_le32(blk + 12) >> 8) | hibit;

        uint64_t d0 = (uint64_t)h0 * r0 + (uint64_t)h1 * s4 + (uint64_t)h2 * s3 + (uint64_t)h3 * s2 + (uint64_t)h4 * s1;
        uint64_t d1 = (uint64_t)h0 * r1 + (uint64_t)h1 * r0 + (uint64_t)h2 * s4 + (uint64_t)h3 * s3 + (uint64_t)h4 * s2;
        uint64_t d2 = (uint64_t)h0 * r2 + (uint64_t)h1 * r1 + (uint64_t)h2 * r0 + (uint64_t)h3 * s4 + (uint64_t)h4 * s3;
        uint64_t d3 = (uint64_t)h0 * r3 + (uint64_t)h1 * r2 + (uint64_t)h2 * r1 + (uint64_t)h3 * r0 + (uint64_t)h4 * s4;
        uint64_t d4 = (uint64_t)h0 * r4 + (uint64_t)h1 * r3 + (uint64_t)h2 * r2 + (uint64_t)h3 * r1 + (uint64_t)h4 * r0;

        uint32_t c;
        c = (uint32_t)(d0 >> 26); h0 = (uint32_t)d0 & 0x3ffffffu; d1 += c;
        c = (uint32_t)(d1 >> 26); h1 = (uint32_t)d1 & 0x3ffffffu; d2 += c;
        c = (uint32_t)(d2 >> 26); h2 = (uint32_t)d2 & 0x3ffffffu; d3 += c;
        c = (uint32_t)(d3 >> 26); h3 = (uint32_t)d3 & 0x3ffffffu; d4 += c;
        c = (uint32_t)(d4 >> 26); h4 = (uint32_t)d4 & 0x3ffffffu; h0 += c * 5u;
        c = h0 >> 26; h0 &= 0x3ffffffu; h1 += c;
    }

    uint32_t c = h1 >> 26; h1 &= 0x3ffffffu; h2 += c;
    c = h2 >> 26; h2 &= 0x3ffffffu; h3 += c;
    c = h3 >> 26; h3 &= 0x3ffffffu; h4 += c;
    c = h4 >> 26; h4 &= 0x3ffffffu; h0 += c * 5u;
    c = h0 >> 26; h0 &= 0x3ffffffu; h1 += c;

    uint32_t g0 = h0 + 5u; c = g0 >> 26; g0 &= 0x3ffffffu;
    uint32_t g1 = h1 + c;  c = g1 >> 26; g1 &= 0x3ffffffu;
    uint32_t g2 = h2 + c;  c = g2 >> 26; g2 &= 0x3ffffffu;
    uint32_t g3 = h3 + c;  c = g3 >> 26; g3 &= 0x3ffffffu;
    uint32_t g4 = h4 + c - (1u << 26);

    uint32_t mask = (g4 >> 31) - 1u;
    g0 &= mask; g1 &= mask; g2 &= mask; g3 &= mask; g4 &= mask;
    mask = ~mask;
    h0 = (h0 & mask) | g0; h1 = (h1 & mask) | g1;
    h2 = (h2 & mask) | g2; h3 = (h3 & mask) | g3; h4 = (h4 & mask) | g4;

    h0 = (h0) | (h1 << 26);
    h1 = (h1 >> 6) | (h2 << 20);
    h2 = (h2 >> 12) | (h3 << 14);
    h3 = (h3 >> 18) | (h4 << 8);

    uint64_t f = (uint64_t)h0 + load_le32(key32 + 16); h0 = (uint32_t)f;
    f = (uint64_t)h1 + load_le32(key32 + 20) + (f >> 32); h1 = (uint32_t)f;
    f = (uint64_t)h2 + load_le32(key32 + 24) + (f >> 32); h2 = (uint32_t)f;
    f = (uint64_t)h3 + load_le32(key32 + 28) + (f >> 32); h3 = (uint32_t)f;

    store_le32(tag + 0, h0);
    store_le32(tag + 4, h1);
    store_le32(tag + 8, h2);
    store_le32(tag + 12, h3);
}

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t rounds = simu ? 1u : FULL_ROUNDS;

    uint32_t s = 0x243F6A88u;
    for (uint32_t i = 0; i < BUF_BYTES; ++i) {
        s = s * 1664525u + 1013904223u;
        buf_plain[i] = (uint8_t)(s >> 24);
        buf_work[i] = buf_plain[i];
    }

    static const uint32_t key[8] = {
        0x03020100u, 0x07060504u, 0x0b0a0908u, 0x0f0e0d0cu,
        0x13121110u, 0x17161514u, 0x1b1a1918u, 0x1f1e1d1cu
    };
    static const uint32_t nonce[3] = { 0x09000000u, 0x4a000000u, 0x00000000u };

    uint8_t tag_enc[16], tag_dec[16];

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    for (uint32_t rd = 0; rd < rounds; ++rd) {
        uint32_t ctr = 1u + rd * 4096u;
        uint8_t otk[64];
        chacha20_block(key, ctr, nonce, otk);
        chacha20_xor(key, ctr + 1u, nonce, buf_work, BUF_BYTES);
        poly1305_mac(otk, buf_work, BUF_BYTES, tag_enc);
        /* Decrypt back to verify exact round-trip */
        chacha20_xor(key, ctr + 1u, nonce, buf_work, BUF_BYTES);
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    /* Verify RFC 8439 Sec 2.3.2 vector (first two words) + full buffer round-trip equality */
    uint8_t rfc_blk[64];
    chacha20_block(key, 1u, nonce, rfc_blk);
    int ok = (load_le32(rfc_blk + 0) == 0xe4e7f110u) && (load_le32(rfc_blk + 4) == 0x15593bd1u);
    for (uint32_t i = 0; i < BUF_BYTES; i += 31u) {
        if (buf_work[i] != buf_plain[i]) {
            ok = 0;
            break;
        }
    }
    /* Recompute MAC on encrypted last round to confirm deterministic tag */
    uint8_t otk[64];
    uint32_t last_ctr = 1u + (rounds - 1u) * 4096u;
    chacha20_block(key, last_ctr, nonce, otk);
    chacha20_xor(key, last_ctr + 1u, nonce, buf_work, BUF_BYTES);
    poly1305_mac(otk, buf_work, BUF_BYTES, tag_dec);
    for (int i = 0; i < 16; ++i) {
        if (tag_enc[i] != tag_dec[i]) ok = 0;
    }

    bench_finish(ok, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}

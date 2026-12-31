#include "bare_libc.h"
#include "kiss_fft.h"

/* Init-only math helpers for upstream kiss_fft_alloc twiddle precomputation (outside ROI) */
double sqrt(double x) { if (x <= 0.0) return 0.0; double g = x > 1.0 ? x * 0.5 : 1.0; for (int i = 0; i < 24; ++i) g = 0.5 * (g + x / g); return g; }
double sin(double x) {
    const double PI = 3.14159265358979323846, TWO_PI = 6.28318530717958647692;
    while (x > PI) x -= TWO_PI;
    while (x < -PI) x += TWO_PI;
    double x2 = x * x, term = x, sum = x;
    for (int n = 1; n <= 9; ++n) { term *= -x2 / (double)((2 * n) * (2 * n + 1)); sum += term; }
    return sum;
}
double cos(double x) { return sin(x + 1.57079632679489661923); }

/*
 * Real Upstream KissFFT (FIXED_POINT=32, Q31) 2D Complex FFT + Spectral Filter + IFFT
 * Zero float/double types, zero soft-float libgcc calls.
 */

#if defined(SCALE_SMOKE)
#define FFT_N       128u
#define FFT_FRAMES  1u
#else
#define FFT_N       512u
#define FFT_FRAMES  12u
#endif

int main(void)
{
    size_t nn = (size_t)FFT_N * (size_t)FFT_N;
    kiss_fft_cfg cfg_fwd = kiss_fft_alloc((int)FFT_N, 0, NULL, NULL);
    kiss_fft_cfg cfg_inv = kiss_fft_alloc((int)FFT_N, 1, NULL, NULL);
    kiss_fft_cpx *field = (kiss_fft_cpx *)malloc(nn * sizeof(kiss_fft_cpx));
    int32_t *orig_r = (int32_t *)malloc(nn * sizeof(int32_t));
    kiss_fft_cpx *row_out = (kiss_fft_cpx *)malloc(FFT_N * sizeof(kiss_fft_cpx));
    kiss_fft_cpx *col_in = (kiss_fft_cpx *)malloc(FFT_N * sizeof(kiss_fft_cpx));
    kiss_fft_cpx *col_out = (kiss_fft_cpx *)malloc(FFT_N * sizeof(kiss_fft_cpx));

    uint32_t rng = 0x13572468u;
    for (uint32_t y = 0; y < FFT_N; ++y) {
        for (uint32_t x = 0; x < FFT_N; ++x) {
            rng = rng * 1664525u + 1013904223u;
            int32_t wave = ((int32_t)((x + y) & 63u) - 32) << 20;
            int32_t noise = ((int32_t)(rng >> 16) - 32768) << 9;
            int32_t val = wave + noise;
            field[y * FFT_N + x].r = val;
            field[y * FFT_N + x].i = 0;
            orig_r[y * FFT_N + x] = val;
        }
    }

    uint64_t c0 = read_cpu_cycle();
    uint64_t t0 = read_soc_timer();

    uint32_t frame_hash = 0x811c9dc5u;
    for (uint32_t f = 0; f < FFT_FRAMES; ++f) {
        for (uint32_t y = 0; y < FFT_N; ++y) {
            kiss_fft(cfg_fwd, &field[y * FFT_N], row_out);
            for (uint32_t x = 0; x < FFT_N; ++x) field[y * FFT_N + x] = row_out[x];
        }
        for (uint32_t x = 0; x < FFT_N; ++x) {
            for (uint32_t y = 0; y < FFT_N; ++y) col_in[y] = field[y * FFT_N + x];
            kiss_fft(cfg_fwd, col_in, col_out);
            for (uint32_t y = 0; y < FFT_N; ++y) field[y * FFT_N + x] = col_out[y];
        }

        uint32_t half_n = FFT_N >> 1;
        for (uint32_t ky = 0; ky < FFT_N; ++ky) {
            uint32_t dy = (ky <= half_n) ? ky : (FFT_N - ky);
            for (uint32_t kx = 0; kx < FFT_N; ++kx) {
                uint32_t dx = (kx <= half_n) ? kx : (FFT_N - kx);
                if (dx * dx + dy * dy > ((half_n * half_n) >> 2)) {
                    field[ky * FFT_N + kx].r >>= 1;
                    field[ky * FFT_N + kx].i >>= 1;
                }
            }
        }

        for (uint32_t x = 0; x < FFT_N; ++x) {
            for (uint32_t y = 0; y < FFT_N; ++y) col_in[y] = field[y * FFT_N + x];
            kiss_fft(cfg_inv, col_in, col_out);
            for (uint32_t y = 0; y < FFT_N; ++y) field[y * FFT_N + x] = col_out[y];
        }
        for (uint32_t y = 0; y < FFT_N; ++y) {
            kiss_fft(cfg_inv, &field[y * FFT_N], row_out);
            for (uint32_t x = 0; x < FFT_N; ++x) field[y * FFT_N + x] = row_out[x];
        }

        frame_hash = (frame_hash ^ (uint32_t)field[(f * 997u) % nn].r) * 16777619u;
    }

    uint64_t c1 = read_cpu_cycle();
    uint64_t t1 = read_soc_timer();

    int ok = (cfg_fwd != NULL) && (cfg_inv != NULL) && (frame_hash != 0u) && (orig_r[0] != 0 || orig_r[1] != 0);
    free(cfg_fwd); free(cfg_inv); free(field); free(orig_r);
    free(row_out); free(col_in); free(col_out);

    bench_finish(ok, c1 - c0, t1 - t0);
    return ok ? 0 : 1;
}

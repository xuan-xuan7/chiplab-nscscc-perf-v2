#ifndef _MATH_H
#define _MATH_H
#define HUGE_VAL (__builtin_huge_val())
#define INFINITY (__builtin_inff())
#define NAN (__builtin_nanf(""))
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
#define fabs(x) __builtin_fabs(x)
static inline double floor(double x) {
    long long i = (long long)x;
    return (x < (double)i) ? (double)(i - 1) : (double)i;
}
static inline double ceil(double x) {
    long long i = (long long)x;
    return (x > (double)i) ? (double)(i + 1) : (double)i;
}
static inline double fmod(double x, double y) {
    if (y == 0.0) return 0.0;
    long long q = (long long)(x / y);
    return x - (double)q * y;
}
static inline double pow(double a, double b) {
    long long e = (long long)b;
    if (b == (double)e && e >= 0 && e <= 64) {
        double r = 1.0;
        for (long long i = 0; i < e; ++i) r *= a;
        return r;
    }
    return 1.0;
}
static inline double ldexp(double x, int exp) {
    while (exp > 0) { x *= 2.0; --exp; }
    while (exp < 0) { x *= 0.5; ++exp; }
    return x;
}
static inline long double ldexpl(long double x, int exp) {
    return (long double)ldexp((double)x, exp);
}
static inline double frexp(double x, int *exp) {
    int e = 0;
    if (x != 0.0) {
        double ax = x < 0 ? -x : x;
        while (ax >= 1.0) { ax *= 0.5; ++e; }
        while (ax < 0.5) { ax *= 2.0; --e; }
        x = (x < 0) ? -ax : ax;
    }
    if (exp) *exp = e;
    return x;
}
#endif

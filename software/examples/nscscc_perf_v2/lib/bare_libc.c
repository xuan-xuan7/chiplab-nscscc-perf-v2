#include "bare_libc.h"
#include <limits.h>

int errno = 0;

extern char __heap_start[];
extern char __heap_end[];

typedef struct BlockHdr {
    size_t size; /* payload size in bytes (16-byte aligned) */
    int free;
    int bin_idx;
    struct BlockHdr *next;
    struct BlockHdr *prev;
    struct BlockHdr *fnext;
    struct BlockHdr *fprev;
} BlockHdr;

#define HDR_SIZE ((sizeof(BlockHdr) + 15u) & ~15u)
#define ALIGN16(x) (((x) + 15u) & ~15u)
#define NUM_BINS 24

static BlockHdr *g_head = NULL;
static BlockHdr *g_free_bins[NUM_BINS];
static size_t g_heap_used = 0;
static size_t g_heap_peak = 0;

static int bin_for_size(size_t sz)
{
    size_t units = sz >> 4;
    int b = 0;
    while (units > 1u && b + 1 < NUM_BINS) {
        units >>= 1;
        ++b;
    }
    return b;
}

static void bin_insert(BlockHdr *b)
{
    int idx = bin_for_size(b->size);
    b->free = 1;
    b->bin_idx = idx;
    b->fprev = NULL;
    b->fnext = g_free_bins[idx];
    if (g_free_bins[idx]) g_free_bins[idx]->fprev = b;
    g_free_bins[idx] = b;
}

static void bin_remove(BlockHdr *b)
{
    int idx = b->bin_idx;
    if (b->fprev) b->fprev->fnext = b->fnext;
    else g_free_bins[idx] = b->fnext;
    if (b->fnext) b->fnext->fprev = b->fprev;
    b->fprev = NULL;
    b->fnext = NULL;
    b->free = 0;
}

static void heap_init(void)
{
    if (g_head != NULL) return;
    uintptr_t start = ((uintptr_t)__heap_start + 15u) & ~(uintptr_t)15u;
    uintptr_t end = (uintptr_t)__heap_end & ~(uintptr_t)15u;
    if (end <= start + HDR_SIZE + 16u) return;
    for (int i = 0; i < NUM_BINS; ++i) g_free_bins[i] = NULL;
    g_head = (BlockHdr *)start;
    g_head->size = (size_t)(end - start - HDR_SIZE);
    g_head->next = NULL;
    g_head->prev = NULL;
    bin_insert(g_head);
}

size_t bare_heap_used(void) { return g_heap_used; }
size_t bare_heap_peak(void) { return g_heap_peak; }

void *malloc(size_t size)
{
    if (size == 0) size = 16;
    size = ALIGN16(size);
    heap_init();

    int b0 = bin_for_size(size);
    BlockHdr *chosen = NULL;
    int scanned = 0;
    for (BlockHdr *b = g_free_bins[b0]; b != NULL && scanned < 16; b = b->fnext, ++scanned) {
        if (b->size >= size) { chosen = b; break; }
    }
    if (!chosen) {
        for (int bi = b0 + 1; bi < NUM_BINS; ++bi) {
            if (g_free_bins[bi]) {
                chosen = g_free_bins[bi];
                break;
            }
        }
    }
    if (!chosen) {
        for (BlockHdr *b = g_free_bins[b0]; b != NULL; b = b->fnext) {
            if (b->size >= size) { chosen = b; break; }
        }
    }
    if (!chosen) return NULL;

    bin_remove(chosen);
    if (chosen->size >= size + HDR_SIZE + 32u) {
        BlockHdr *nb = (BlockHdr *)((uint8_t *)chosen + HDR_SIZE + size);
        nb->size = chosen->size - size - HDR_SIZE;
        nb->next = chosen->next;
        nb->prev = chosen;
        if (chosen->next) chosen->next->prev = nb;
        chosen->next = nb;
        chosen->size = size;
        bin_insert(nb);
    }
    g_heap_used += chosen->size;
    if (g_heap_used > g_heap_peak) g_heap_peak = g_heap_used;
    return (void *)((uint8_t *)chosen + HDR_SIZE);
}

void free(void *ptr)
{
    if (!ptr) return;
    BlockHdr *b = (BlockHdr *)((uint8_t *)ptr - HDR_SIZE);
    if (b->free) return;
    if (g_heap_used >= b->size) g_heap_used -= b->size;
    if (b->next && b->next->free) {
        BlockHdr *n = b->next;
        bin_remove(n);
        b->size += HDR_SIZE + n->size;
        b->next = n->next;
        if (n->next) n->next->prev = b;
    }
    if (b->prev && b->prev->free) {
        BlockHdr *p = b->prev;
        bin_remove(p);
        p->size += HDR_SIZE + b->size;
        p->next = b->next;
        if (b->next) b->next->prev = p;
        b = p;
    }
    bin_insert(b);
}

void *calloc(size_t nmemb, size_t size)
{
    if (nmemb != 0 && size > (size_t)-1 / nmemb) return NULL;
    size_t total = nmemb * size;
    void *p = malloc(total);
    if (p) memset(p, 0, total);
    return p;
}

void *realloc(void *ptr, size_t size)
{
    if (!ptr) return malloc(size);
    if (size == 0) {
        free(ptr);
        return NULL;
    }
    BlockHdr *b = (BlockHdr *)((uint8_t *)ptr - HDR_SIZE);
    size_t aligned = ALIGN16(size);
    if (b->size >= aligned) return ptr;
    if (b->next && b->next->free && b->size + HDR_SIZE + b->next->size >= aligned) {
        BlockHdr *n = b->next;
        size_t old_sz = b->size;
        bin_remove(n);
        b->size += HDR_SIZE + n->size;
        b->next = n->next;
        if (n->next) n->next->prev = b;
        if (b->size >= aligned + HDR_SIZE + 32u) {
            BlockHdr *nb = (BlockHdr *)((uint8_t *)b + HDR_SIZE + aligned);
            nb->size = b->size - aligned - HDR_SIZE;
            nb->next = b->next;
            nb->prev = b;
            if (b->next) b->next->prev = nb;
            b->next = nb;
            b->size = aligned;
            bin_insert(nb);
        }
        g_heap_used += (b->size - old_sz);
        if (g_heap_used > g_heap_peak) g_heap_peak = g_heap_used;
        return ptr;
    }
    void *np = malloc(size);
    if (!np) return NULL;
    memcpy(np, ptr, b->size < size ? b->size : size);
    free(ptr);
    return np;
}

void *memcpy(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    while (n >= 4 && (((uintptr_t)d & 3u) == 0) && (((uintptr_t)s & 3u) == 0)) {
        *(uint32_t *)d = *(const uint32_t *)s;
        d += 4; s += 4; n -= 4;
    }
    while (n--) *d++ = *s++;
    return dst;
}

void *memmove(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    if (d == s || n == 0) return dst;
    if (d < s) {
        while (n--) *d++ = *s++;
    } else {
        d += n; s += n;
        while (n--) *--d = *--s;
    }
    return dst;
}

void *memset(void *s, int c, size_t n)
{
    uint8_t *p = (uint8_t *)s;
    uint8_t v = (uint8_t)c;
    uint32_t w = (uint32_t)v * 0x01010101u;
    while (n >= 4 && (((uintptr_t)p & 3u) == 0)) {
        *(uint32_t *)p = w;
        p += 4; n -= 4;
    }
    while (n--) *p++ = v;
    return s;
}

int memcmp(const void *s1, const void *s2, size_t n)
{
    const uint8_t *a = (const uint8_t *)s1;
    const uint8_t *b = (const uint8_t *)s2;
    for (size_t i = 0; i < n; ++i) {
        if (a[i] != b[i]) return (int)a[i] - (int)b[i];
    }
    return 0;
}

void *memchr(const void *s, int c, size_t n)
{
    const uint8_t *p = (const uint8_t *)s;
    uint8_t v = (uint8_t)c;
    for (size_t i = 0; i < n; ++i) {
        if (p[i] == v) return (void *)(p + i);
    }
    return NULL;
}

size_t strlen(const char *s)
{
    const char *p = s;
    while (*p) ++p;
    return (size_t)(p - s);
}

size_t strnlen(const char *s, size_t maxlen)
{
    size_t i = 0;
    while (i < maxlen && s[i]) ++i;
    return i;
}

char *strcpy(char *dst, const char *src)
{
    char *r = dst;
    while ((*dst++ = *src++) != '\0') {}
    return r;
}

char *strncpy(char *dst, const char *src, size_t n)
{
    size_t i = 0;
    for (; i < n && src[i] != '\0'; ++i) dst[i] = src[i];
    for (; i < n; ++i) dst[i] = '\0';
    return dst;
}

char *strcat(char *dst, const char *src)
{
    char *p = dst;
    while (*p) ++p;
    while ((*p++ = *src++) != '\0') {}
    return dst;
}

char *strncat(char *dst, const char *src, size_t n)
{
    char *p = dst;
    while (*p) ++p;
    size_t i = 0;
    for (; i < n && src[i] != '\0'; ++i) *p++ = src[i];
    *p = '\0';
    return dst;
}

int strcmp(const char *s1, const char *s2)
{
    while (*s1 && *s1 == *s2) { ++s1; ++s2; }
    return (int)(unsigned char)*s1 - (int)(unsigned char)*s2;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        if (s1[i] != s2[i]) return (int)(unsigned char)s1[i] - (int)(unsigned char)s2[i];
        if (s1[i] == '\0') return 0;
    }
    return 0;
}

int strcoll(const char *s1, const char *s2)
{
    return strcmp(s1, s2);
}

char *strchr(const char *s, int c)
{
    char ch = (char)c;
    for (; *s; ++s) {
        if (*s == ch) return (char *)s;
    }
    return ch == '\0' ? (char *)s : NULL;
}

char *strrchr(const char *s, int c)
{
    char ch = (char)c;
    const char *last = NULL;
    for (; *s; ++s) {
        if (*s == ch) last = s;
    }
    return ch == '\0' ? (char *)s : (char *)last;
}

char *strstr(const char *haystack, const char *needle)
{
    if (*needle == '\0') return (char *)haystack;
    size_t nlen = strlen(needle);
    for (; *haystack; ++haystack) {
        if (*haystack == *needle && strncmp(haystack, needle, nlen) == 0) {
            return (char *)haystack;
        }
    }
    return NULL;
}

size_t strspn(const char *s, const char *accept)
{
    size_t cnt = 0;
    while (*s && strchr(accept, *s)) { ++s; ++cnt; }
    return cnt;
}

size_t strcspn(const char *s, const char *reject)
{
    size_t cnt = 0;
    while (*s && !strchr(reject, *s)) { ++s; ++cnt; }
    return cnt;
}

char *strpbrk(const char *s, const char *accept)
{
    for (; *s; ++s) {
        if (strchr(accept, *s)) return (char *)s;
    }
    return NULL;
}

char *strerror(int errnum)
{
    (void)errnum;
    return (char *)"bare-metal error";
}

char *strdup(const char *s)
{
    size_t len = strlen(s) + 1u;
    char *p = (char *)malloc(len);
    if (p) memcpy(p, s, len);
    return p;
}

float strtof(const char *nptr, char **endptr) { return (float)strtod(nptr, endptr); }
long double strtold(const char *nptr, char **endptr) { return (long double)strtod(nptr, endptr); }

static void swap_bytes(uint8_t *a, uint8_t *b, size_t sz)
{
    while (sz--) {
        uint8_t t = *a;
        *a++ = *b;
        *b++ = t;
    }
}

static void qsort_rec(uint8_t *base, size_t lo, size_t hi, size_t size, int (*cmp)(const void *, const void *))
{
    while (lo < hi) {
        size_t mid = lo + ((hi - lo) >> 1);
        swap_bytes(base + mid * size, base + hi * size, size);
        uint8_t *pivot = base + hi * size;
        size_t i = lo;
        for (size_t j = lo; j < hi; ++j) {
            if (cmp(base + j * size, pivot) < 0) {
                swap_bytes(base + i * size, base + j * size, size);
                ++i;
            }
        }
        swap_bytes(base + i * size, base + hi * size, size);
        if (i - lo < hi - i) {
            if (i > 0) qsort_rec(base, lo, i - 1, size, cmp);
            lo = i + 1;
        } else {
            qsort_rec(base, i + 1, hi, size, cmp);
            if (i == 0) break;
            hi = i - 1;
        }
    }
}

void qsort(void *base, size_t nmemb, size_t size, int (*compar)(const void *, const void *))
{
    if (nmemb <= 1 || size == 0) return;
    qsort_rec((uint8_t *)base, 0, nmemb - 1, size, compar);
}

int abs(int j) { return j < 0 ? -j : j; }
long labs(long j) { return j < 0 ? -j : j; }

static int is_space_ch(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

static int digit_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'z') return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    return -1;
}

unsigned long long strtoull(const char *nptr, char **endptr, int base)
{
    const char *s = nptr;
    while (is_space_ch(*s)) ++s;
    int neg = 0;
    if (*s == '-') { neg = 1; ++s; }
    else if (*s == '+') { ++s; }
    if ((base == 0 || base == 16) && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2; base = 16;
    } else if (base == 0) {
        base = (s[0] == '0') ? 8 : 10;
    }
    unsigned long long acc = 0;
    int any = 0;
    for (;;) {
        int d = digit_val(*s);
        if (d < 0 || d >= base) break;
        acc = acc * (unsigned long long)base + (unsigned long long)d;
        any = 1;
        ++s;
    }
    if (endptr) *endptr = (char *)(any ? s : nptr);
    return neg ? (unsigned long long)(-(long long)acc) : acc;
}

long long strtoll(const char *nptr, char **endptr, int base)
{
    const char *s = nptr;
    while (is_space_ch(*s)) ++s;
    int neg = 0;
    if (*s == '-') { neg = 1; ++s; }
    else if (*s == '+') { ++s; }
    char *ep = NULL;
    unsigned long long v = strtoull(s, &ep, base);
    if (endptr) *endptr = (ep == s) ? (char *)nptr : ep;
    return neg ? -(long long)v : (long long)v;
}

long strtol(const char *nptr, char **endptr, int base)
{
    return (long)strtoll(nptr, endptr, base);
}

unsigned long strtoul(const char *nptr, char **endptr, int base)
{
    return (unsigned long)strtoull(nptr, endptr, base);
}

int atoi(const char *nptr) { return (int)strtol(nptr, NULL, 10); }
long atol(const char *nptr) { return strtol(nptr, NULL, 10); }

double strtod(const char *nptr, char **endptr)
{
    const char *s = nptr;
    while (is_space_ch(*s)) ++s;
    int neg = 0;
    if (*s == '-') { neg = 1; ++s; }
    else if (*s == '+') { ++s; }
    double val = 0.0;
    int any = 0;
    while (*s >= '0' && *s <= '9') {
        val = val * 10.0 + (double)(*s - '0');
        any = 1; ++s;
    }
    if (*s == '.') {
        ++s;
        double frac = 0.1;
        while (*s >= '0' && *s <= '9') {
            val += (double)(*s - '0') * frac;
            frac *= 0.1;
            any = 1; ++s;
        }
    }
    if (endptr) *endptr = (char *)(any ? s : nptr);
    return neg ? -val : val;
}

void abort(void)
{
    bench_finish(0, 0, 0);
    for (;;) {}
}

void exit(int status)
{
    bench_finish(status == 0 ? 1 : 0, 0, 0);
    for (;;) {}
}

char *getenv(const char *name)
{
    (void)name;
    return NULL;
}

static void fmt_putc(char *buf, size_t cap, size_t *pos, char ch)
{
    if (*pos + 1 < cap && buf != NULL) {
        buf[*pos] = ch;
    }
    (*pos)++;
}

static void fmt_uint(char *buf, size_t cap, size_t *pos, unsigned long long v, unsigned base, int upper, int width, char pad)
{
    char tmp[32];
    int len = 0;
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    do {
        tmp[len++] = digits[v % base];
        v /= base;
    } while (v != 0 && len < 32);
    for (int i = len; i < width; ++i) fmt_putc(buf, cap, pos, pad);
    while (len > 0) fmt_putc(buf, cap, pos, tmp[--len]);
}

int vsnprintf(char *str, size_t size, const char *format, va_list ap)
{
    size_t pos = 0;
    for (const char *p = format; *p; ++p) {
        if (*p != '%') {
            fmt_putc(str, size, &pos, *p);
            continue;
        }
        ++p;
        char pad = ' ';
        if (*p == '0') { pad = '0'; ++p; }
        int width = 0;
        while (*p >= '0' && *p <= '9') {
            width = width * 10 + (*p - '0');
            ++p;
        }
        int lcnt = 0;
        while (*p == 'l') { ++lcnt; ++p; }
        if (*p == 'z') { ++p; }
        char spec = *p;
        if (spec == '\0') break;
        if (spec == '%') {
            fmt_putc(str, size, &pos, '%');
        } else if (spec == 'c') {
            char ch = (char)va_arg(ap, int);
            fmt_putc(str, size, &pos, ch);
        } else if (spec == 's') {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            while (*s) fmt_putc(str, size, &pos, *s++);
        } else if (spec == 'd' || spec == 'i') {
            long long sv = (lcnt >= 2) ? va_arg(ap, long long) : (lcnt == 1 ? (long long)va_arg(ap, long) : (long long)va_arg(ap, int));
            unsigned long long uv;
            if (sv < 0) {
                fmt_putc(str, size, &pos, '-');
                uv = (unsigned long long)(-(sv + 1)) + 1ull;
                if (width > 0) --width;
            } else {
                uv = (unsigned long long)sv;
            }
            fmt_uint(str, size, &pos, uv, 10, 0, width, pad);
        } else if (spec == 'u' || spec == 'x' || spec == 'X' || spec == 'p') {
            unsigned long long uv = (spec == 'p') ? (unsigned long long)(uintptr_t)va_arg(ap, void *)
                : (lcnt >= 2 ? va_arg(ap, unsigned long long)
                             : (lcnt == 1 ? (unsigned long long)va_arg(ap, unsigned long)
                                          : (unsigned long long)va_arg(ap, unsigned int)));
            unsigned base = (spec == 'u') ? 10u : 16u;
            if (spec == 'p') { fmt_putc(str, size, &pos, '0'); fmt_putc(str, size, &pos, 'x'); }
            fmt_uint(str, size, &pos, uv, base, spec == 'X', width, pad);
        } else {
            fmt_putc(str, size, &pos, '%');
            fmt_putc(str, size, &pos, spec);
        }
    }
    if (size > 0 && str != NULL) {
        str[pos < size ? pos : size - 1] = '\0';
    }
    return (int)pos;
}

int snprintf(char *str, size_t size, const char *format, ...)
{
    va_list ap;
    va_start(ap, format);
    int r = vsnprintf(str, size, format, ap);
    va_end(ap);
    return r;
}

int sprintf(char *str, const char *format, ...)
{
    va_list ap;
    va_start(ap, format);
    int r = vsnprintf(str, (size_t)0x7fffffff, format, ap);
    va_end(ap);
    return r;
}

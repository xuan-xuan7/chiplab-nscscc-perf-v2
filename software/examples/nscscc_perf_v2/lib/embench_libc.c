#include <stddef.h>
#include <stdint.h>

void *memcpy(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; ++i) d[i] = s[i];
    return dst;
}

void *memmove(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    if (d == s || n == 0) return dst;
    if (d < s) {
        for (size_t i = 0; i < n; ++i) d[i] = s[i];
    } else {
        for (size_t i = n; i > 0; --i) d[i - 1] = s[i - 1];
    }
    return dst;
}

void *memset(void *dst, int c, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    uint8_t v = (uint8_t)c;
    for (size_t i = 0; i < n; ++i) d[i] = v;
    return dst;
}

int memcmp(const void *s1, const void *s2, size_t n) {
    const uint8_t *a = (const uint8_t *)s1;
    const uint8_t *b = (const uint8_t *)s2;
    for (size_t i = 0; i < n; ++i) {
        if (a[i] != b[i]) return (int)a[i] - (int)b[i];
    }
    return 0;
}

size_t strlen(const char *s) {
    size_t n = 0;
    while (s[n] != '\0') ++n;
    return n;
}

int strcmp(const char *s1, const char *s2) {
    while (*s1 != '\0' && *s1 == *s2) {
        ++s1;
        ++s2;
    }
    return (int)(uint8_t)*s1 - (int)(uint8_t)*s2;
}

int strncmp(const char *s1, const char *s2, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        if (s1[i] != s2[i]) return (int)(uint8_t)s1[i] - (int)(uint8_t)s2[i];
        if (s1[i] == '\0') return 0;
    }
    return 0;
}

char *strchr(const char *s, int c) {
    char target = (char)c;
    while (*s != '\0') {
        if (*s == target) return (char *)s;
        ++s;
    }
    return (target == '\0') ? (char *)s : NULL;
}

int isspace(int c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

int isdigit(int c) {
    return c >= '0' && c <= '9';
}

int isalpha(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int isalnum(int c) {
    return isalpha(c) || isdigit(c);
}

int isxdigit(int c) {
    return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

int tolower(int c) {
    return (c >= 'A' && c <= 'Z') ? (c - 'A' + 'a') : c;
}

int toupper(int c) {
    return (c >= 'a' && c <= 'z') ? (c - 'a' + 'A') : c;
}

int printf(const char *fmt, ...) {
    (void)fmt;
    return 0;
}

int puts(const char *s) {
    (void)s;
    return 0;
}

static uint16_t g_ctype_b[384];
static int32_t g_ctype_tolower[384];
static int g_ctype_inited = 0;

static void init_ctype_tables(void) {
    if (g_ctype_inited) return;
    for (int i = 0; i < 384; ++i) {
        int c = i - 128;
        uint16_t flags = 0;
        if (c >= 0 && c <= 127) {
            if (c >= 'A' && c <= 'Z') flags |= 0x0100u | 0x0400u | 0x0008u | 0x4000u | 0x8000u;
            if (c >= 'a' && c <= 'z') flags |= 0x0200u | 0x0400u | 0x0008u | 0x4000u | 0x8000u;
            if (c >= '0' && c <= '9') flags |= 0x0800u | 0x1000u | 0x0008u | 0x4000u | 0x8000u;
            if ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) flags |= 0x1000u;
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f') flags |= 0x2000u;
            if (c == ' ' || c == '\t') flags |= 0x0001u;
            if (c < 0x20 || c == 0x7f) flags |= 0x0002u;
            if (c >= 0x20 && c < 0x7f) flags |= 0x4000u;
            if (c > 0x20 && c < 0x7f) {
                flags |= 0x8000u;
                if (!(flags & 0x0008u)) flags |= 0x0004u;
            }
        }
        g_ctype_b[i] = flags;
        g_ctype_tolower[i] = (c >= 'A' && c <= 'Z') ? (c - 'A' + 'a') : c;
    }
    g_ctype_inited = 1;
}

const uint16_t **__ctype_b_loc(void) {
    static const uint16_t *ptr = &g_ctype_b[128];
    init_ctype_tables();
    return &ptr;
}

const int32_t **__ctype_tolower_loc(void) {
    static const int32_t *ptr = &g_ctype_tolower[128];
    init_ctype_tables();
    return &ptr;
}

#ifndef _LOCALE_H
#define _LOCALE_H
#define LC_ALL 0
#define LC_NUMERIC 1
struct lconv { char *decimal_point; };
static inline struct lconv *localeconv(void) {
    static struct lconv lc = { (char *)"." };
    return &lc;
}
static inline char *setlocale(int cat, const char *loc) { (void)cat; (void)loc; return (char *)"C"; }
#endif

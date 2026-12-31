#ifndef _TIME_H
#define _TIME_H
#include <stdint.h>
typedef long time_t;
typedef long clock_t;
#define CLOCKS_PER_SEC 1000000L
struct tm {
    int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst;
};
static inline time_t time(time_t *t) { if (t) *t = 0; return 0; }
static inline clock_t clock(void) { return 0; }
static inline double difftime(time_t t1, time_t t0) { return (double)(t1 - t0); }
static inline struct tm *gmtime(const time_t *t) { (void)t; return (struct tm *)0; }
static inline struct tm *localtime(const time_t *t) { (void)t; return (struct tm *)0; }
static inline time_t mktime(struct tm *tm) { (void)tm; return 0; }
static inline size_t strftime(char *s, size_t max, const char *fmt, const struct tm *tm) {
    (void)max; (void)fmt; (void)tm; if (s && max) s[0] = '\0'; return 0;
}
#endif

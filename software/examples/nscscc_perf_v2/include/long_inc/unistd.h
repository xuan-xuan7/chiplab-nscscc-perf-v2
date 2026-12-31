#ifndef _UNISTD_H
#define _UNISTD_H
#include <stddef.h>
typedef long ssize_t;
typedef long off_t;
static inline ssize_t read(int fd, void *buf, size_t cnt) { (void)fd; (void)buf; (void)cnt; return 0; }
static inline ssize_t write(int fd, const void *buf, size_t cnt) { (void)fd; (void)buf; return (ssize_t)cnt; }
static inline int close(int fd) { (void)fd; return 0; }
static inline off_t lseek(int fd, off_t off, int w) { (void)fd; (void)off; (void)w; return 0; }
static inline char *getcwd(char *buf, size_t sz) { if (buf && sz > 1) { buf[0] = '/'; buf[1] = 0; } return buf; }
static inline int isatty(int fd) { (void)fd; return 0; }
static inline long sysconf(int name) { (void)name; return 4096; }
static inline int unlink(const char *p) { (void)p; return -1; }
#endif

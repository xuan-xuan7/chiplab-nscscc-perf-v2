#ifndef _STDIO_H
#define _STDIO_H
#include "bare_libc.h"
typedef struct { int unused; } FILE;
#define stdin  ((FILE *)0)
#define stdout ((FILE *)1)
#define stderr ((FILE *)2)
#define EOF (-1)
#define BUFSIZ 512
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
static inline int fprintf(FILE *f, const char *fmt, ...) { (void)f; (void)fmt; return 0; }
static inline int printf(const char *fmt, ...) { (void)fmt; return 0; }
static inline int vfprintf(FILE *f, const char *fmt, va_list ap) { (void)f; (void)fmt; (void)ap; return 0; }
static inline int fgetc(FILE *f) { (void)f; return EOF; }
static inline int getc(FILE *f) { (void)f; return EOF; }
static inline int ungetc(int c, FILE *f) { (void)c; (void)f; return EOF; }
static inline char *fgets(char *s, int n, FILE *f) { (void)s; (void)n; (void)f; return (char *)0; }
static inline int fputc(int c, FILE *f) { (void)c; (void)f; return c; }
static inline int putc(int c, FILE *f) { (void)c; (void)f; return c; }
static inline int fputs(const char *s, FILE *f) { (void)s; (void)f; return 0; }
static inline int puts(const char *s) { (void)s; return 0; }
static inline int fflush(FILE *f) { (void)f; return 0; }
static inline size_t fwrite(const void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)f; return n; }
static inline size_t fread(void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)n; (void)f; return 0; }
static inline FILE *fopen(const char *p, const char *m) { (void)p; (void)m; return NULL; }
static inline FILE *fdopen(int fd, const char *m) { (void)fd; (void)m; return NULL; }
static inline int fileno(FILE *f) { (void)f; return -1; }
static inline int fclose(FILE *f) { (void)f; return 0; }
static inline int ferror(FILE *f) { (void)f; return 0; }
static inline int feof(FILE *f) { (void)f; return 1; }
static inline int remove(const char *p) { (void)p; return -1; }
static inline int rename(const char *a, const char *b) { (void)a; (void)b; return -1; }
static inline FILE *tmpfile(void) { return NULL; }
static inline int sscanf(const char *s, const char *f, ...) { (void)s; (void)f; return 0; }
#endif

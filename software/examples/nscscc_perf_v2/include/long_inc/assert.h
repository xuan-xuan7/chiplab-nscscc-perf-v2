#ifndef _ASSERT_H
#define _ASSERT_H
#include "bare_libc.h"
#ifdef NDEBUG
#define assert(expr) ((void)0)
#else
#define assert(expr) do { if (!(expr)) abort(); } while (0)
#endif
#endif

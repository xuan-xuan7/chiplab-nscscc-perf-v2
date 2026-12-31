#ifndef _SETJMP_H
#define _SETJMP_H
#include <stdint.h>
typedef uint32_t jmp_buf[12];
int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val);
#endif

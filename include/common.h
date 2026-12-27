#ifndef COMMON_H
#define COMMON_H

#include "include_asm.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int size_t;

/* PsyQ's libc (libc2) */
size_t strlen(const char *s);
void *memcpy(void *dst, const void *src, size_t n);
int strcmp(const char *a, const char *b);
char *strncpy(char *dst, const char *src, size_t n);
int strncmp(const char *a, const char *b, size_t n);
int rand(void); // 0 to 0x7FFF

#ifdef __cplusplus
}
#endif

#endif

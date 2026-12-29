#ifndef COMMON_H
#define COMMON_H

#include "asm_macros.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

/* A variable or function the code never reads but the match needs (a frame's
 * padding, a slot the original has, data the original keeps): -Wall doesn't
 * warn about it, and the code is the same. */
#define UNUSED __attribute__((unused))

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int size_t;

/* PsyQ's libc (libc2) */
size_t strlen(const char *s);
void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *p, int c, size_t n);
int strcmp(const char *a, const char *b);
char *strncpy(char *dst, const char *src, size_t n);
int strncmp(const char *a, const char *b, size_t n);
int rand(void); // 0 to 0x7FFF
int abs(int x);
// The game's comparisons take the elements' own types: cast at the calls
void qsort(void *base, size_t n, size_t size,
           int (*cmp)(const void *, const void *));

/* g++'s operators new and delete (libsn), which the game's code also calls by
 * name */
void *__builtin_new(size_t n);
void __builtin_delete(void *p);
void *__builtin_vec_new(size_t n);
void __builtin_vec_delete(void *p);

#ifdef __cplusplus
}

/* Placement new (<new>'s): an object built in storage it was given, its
 * constructor called with no test of the pointer */
inline void *operator new(size_t, void *p) { return p; }

// The game's abs (sra, xor, subu: the libc's and GCC's builtin branch), min
// and max
inline int Abs(int x) { return (x ^ (x >> 31)) - (x >> 31); }
inline int Min(int a, int b) { return a < b ? a : b; }
inline int Max(int a, int b) { return a > b ? a : b; }
// v within lo and hi. A macro, the libraries' kind: v is read again for each
// use (as an inline function, reading it once, the cameras' code differs)
#define ABS(x) ((x) < 0 ? -(x) : (x)) // the branch form (the bike's code)
#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

// A word at an address that may be unaligned: GCC reads and writes it with
// the assembler's ulw and usw (lwl + lwr, swl + swr)
struct UnalignedWord {
  u32 w;
} __attribute__((packed));
// Stores the word v at p, which may be unaligned. A macro in a do-while (0),
// the libraries' kind: the loop's notes around the store keep GCC's scheduler
// from moving the next insns above it, as the original's (LzssDecompress's
// loop counter, decremented after the store)
#define STORE_UNALIGNED(p, v)                                                  \
  do {                                                                         \
    ((UnalignedWord *)(p))->w = (v);                                           \
  } while (0)
#endif

#endif

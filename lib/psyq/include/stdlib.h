/* PsyQ's libc (libc2): the heap, random numbers, abs and qsort. */
#ifndef _STDLIB_H
#define _STDLIB_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void *malloc(unsigned int n);
/* Declared returning int in what the game was built against: with void the
 * registers after the call come out differently. */
int free(void *p);
/* The heap's (lib/psyq/src/heap: HEAP_LARGEST, HEAP_REALLOC): the largest free
 * block's size, and a block resized (shrunk in place, or moved) */
unsigned int HeapLargestFree(void);
void *realloc(void *p, unsigned int n);
void *calloc(unsigned int n, unsigned int size);
int atoi(const char *s);

int rand(void); /* 0 to 0x7FFF */
int abs(int x);
/* The game's comparisons take the elements' own types: cast at the calls */
void qsort(void *base, size_t n, size_t size,
           int (*cmp)(const void *, const void *));

#ifdef __cplusplus
}
#endif

#endif

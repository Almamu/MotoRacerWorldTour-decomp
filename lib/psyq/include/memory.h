/* PsyQ's libc (libc2): blocks of memory copied, filled and compared. */
#ifndef _MEMORY_H
#define _MEMORY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *p, int c, size_t n);
int bcmp(const void *a, const void *b, int n);

#ifdef __cplusplus
}
#endif

#endif

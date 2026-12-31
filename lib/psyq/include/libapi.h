/* libapi: the kernel's calls (critical sections, events, the stack). */
#ifndef _LIBAPI_H_
#define _LIBAPI_H_

#include <kernel.h>

#ifdef __cplusplus
extern "C" {
#endif

int EnterCriticalSection(void);
void ExitCriticalSection(void);
/* The callback as the game's handlers are declared (void, no arguments) */
long OpenEvent(unsigned long desc, long spec, long mode, void (*func)(void));
long EnableEvent(long event);
long SetSp(long sp); /* the stack pointer set, the old one returned */
long TestEvent(long event);
long DisableEvent(long event);
long CloseEvent(long event);
void FlushCache(void);

/* The BIOS's files (the memory cards': "bu00:..."): a descriptor, or -1 */
long open(char *name, unsigned long mode);
long close(long fd);
long lseek(long fd, long offset, long whence);
long read(long fd, void *buf, long n);
long write(long fd, void *buf, long n);
long erase(char *name);
long format(char *name);
/* A directory's first file matching name ("bu00:*") and the next one, into
 * d: d, or 0 when there is none */
struct DIRENTRY *firstfile(char *name, struct DIRENTRY *d);
struct DIRENTRY *nextfile(struct DIRENTRY *d);

#ifdef __cplusplus
}
#endif

#endif

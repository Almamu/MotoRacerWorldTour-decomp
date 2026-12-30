/* libapi: the kernel's calls (critical sections, events, the stack). */
#ifndef _LIBAPI_H_
#define _LIBAPI_H_

#ifdef __cplusplus
extern "C" {
#endif

int EnterCriticalSection(void);
void ExitCriticalSection(void);
/* The callback as the game's handlers are declared (void, no arguments) */
long OpenEvent(unsigned long desc, long spec, long mode, void (*func)(void));
long EnableEvent(long event);
long SetSp(long sp); /* the stack pointer set, the old one returned */

#ifdef __cplusplus
}
#endif

#endif

/* PsyQ's libc (libc2): formatted output, to the debug console or a string. */
#ifndef _STDIO_H
#define _STDIO_H

#ifdef __cplusplus
extern "C" {
#endif

int printf(const char *fmt, ...);
int sprintf(char *buf, const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif

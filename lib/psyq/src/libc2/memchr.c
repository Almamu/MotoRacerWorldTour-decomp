/* libc2 MEMCHR: memchr.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_memchr.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: none. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

void *memchr(u_char *s, int c, int n) {
    if (s == NULL || n <= 0) {
        return NULL;
    }
    while (--n >= 0) {
        if (*s++ == (u_char)c) {
            return s - 1;
        }
    }
    return NULL;
}

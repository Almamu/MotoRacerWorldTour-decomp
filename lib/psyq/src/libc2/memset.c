/* libc2 MEMSET: memset.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_memcpy.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: none (its own file). */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

void *memset(u_char *p, u_char c, int n) {
    u_char *s;

    if (p == NULL) {
        return NULL;
    }
    if (n <= 0) {
        return NULL;
    }
    s = p;
    while (n > 0) {
        *p++ = c;
        n--;
    }
    return s;
}

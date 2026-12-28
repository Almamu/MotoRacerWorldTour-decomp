/* libc2 BZERO: bzero.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_bzero.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: none. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

void *bzero(u_char *p, int n) {
    u_char *s;

    if (p == NULL) {
        return NULL;
    }
    if (n <= 0) {
        return NULL;
    }
    s = p;
    while (n > 0) {
        *p++ = 0;
        n--;
    }
    return s;
}

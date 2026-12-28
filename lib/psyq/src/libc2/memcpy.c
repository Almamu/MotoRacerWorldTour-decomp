/* libc2 MEMCPY: memcpy.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_memcpy.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: none. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

void *memcpy(u_char *dst, u_char *src, int n) {
    u_char *ret = NULL;
    u_char *d;

    if (dst != NULL) {
        d = dst;
        while (n > 0) {
            *dst++ = *src++;
            n--;
        }
        ret = d;
    }
    return ret;
}

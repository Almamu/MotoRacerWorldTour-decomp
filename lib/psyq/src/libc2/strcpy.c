/* libc2 STRCPY: strcpy.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_strcpy.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: none. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

char *strcpy(char *dst, char *src) {
    char *r;

    if (dst == NULL || src == NULL) {
        return NULL;
    }
    r = dst;
    while ((*dst++ = *src++) != 0) {
    }
    return r;
}

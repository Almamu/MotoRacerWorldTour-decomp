/* libc2 STRCAT: strcat.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_strcat.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: none. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

int strlen(char *s);

char *strcat(char *dst, char *src) {
    char *ret;

    if (dst == NULL || src == NULL) {
        return NULL;
    }
    if (dst + strlen(dst) != src + strlen(src)) {
        ret = dst;
        while (*dst++ != 0) {
        }
        dst--;
        while ((*dst++ = *src++) != 0) {
        }
        return ret;
    }
    return NULL;
}

/* libc2 STRNCMP: strncmp.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_strlen.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: none (its own file). */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

int strncmp(char *s1, char *s2, int n) {
    if (s1 == NULL || s2 == NULL) {
        int r = 0;

        if (s1 != s2) {
            r = -1;
            if (s1 != NULL) {
                r = 1;
            }
        }
        return r;
    }
    while (--n >= 0) {
        if (*s1 != *s2++) {
            break;
        }
        if (*s1++ == 0) {
            return 0;
        }
    }
    if (n < 0) {
        return 0;
    }
    return *s1 - s2[-1];
}

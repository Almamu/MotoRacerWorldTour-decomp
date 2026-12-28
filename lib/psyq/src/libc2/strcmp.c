/* libc2 STRCMP: strcmp.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_strcmp.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: none. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

int strcmp(char *s1, char *s2) {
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
    while (*s1 == *s2++) {
        if (*s1++ == 0) {
            return 0;
        }
    }
    return *s1 - s2[-1];
}

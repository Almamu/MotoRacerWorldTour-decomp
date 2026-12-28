/* libc2 STRLEN: strlen.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_strlen.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: none. Built with cygnus-2.7.2-pre970318's cc1
 * (Makefile): 970404's sets the result for NULL from the count's 0. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

int strlen(char *s) {
    int n = 0;
    int ret = 0;

    if (s != NULL) {
        while (*s++ != 0) {
            n++;
        }
        ret = n;
    }
    return ret;
}

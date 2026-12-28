/* libc MEMMOVE: memmove.
 *
 * Adapted from psy-q-decomp's src/c/memmove.c
 * (https://github.com/sozud/psy-q-decomp), which is Copyright (c) 2024 the
 * psy-q-decomp contributors, MIT licence (lib/psyq/LICENSES/psy-q-decomp.txt).
 * Changes: none. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

void *memmove(u_char *dest, u_char *src, int count) {
    if (dest >= src) {
        while (count-- > 0) {
            dest[count] = src[count];
        }
    } else {
        while (count-- > 0) {
            *dest++ = *src++;
        }
    }

    return dest;
}

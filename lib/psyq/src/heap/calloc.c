/* The heap's calloc (the game's only; lib/psyq/src/heap/heap.h). Built
 * with GCC 2.8.1's cc1 (Makefile). */

#include "heap.h"

void *HEAP_CALLOC(unsigned int count, unsigned int n) {
    unsigned int *p;
    unsigned int *q;
    unsigned int rest;

    count *= n;
    p = HEAP_MALLOC(count);
    if (p != 0) {
        count = (count + 3) >> 2;
        rest = count & 3;
        count >>= 2;
        q = p;
        while (count != 0) {
            q[0] = 0;
            q[1] = 0;
            q[2] = 0;
            q[3] = 0;
            q += 4;
            count--;
        }
        while (rest != 0) {
            *q++ = 0;
            rest--;
        }
    }
    return p;
}

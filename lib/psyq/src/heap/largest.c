/* The heap's largest free block's size (lib/psyq/src/heap/heap.h): an
 * object of its own, built with GCC 2.95.2's cc1 and -fno-schedule-insns2,
 * not 2.8.1's as the rest (Makefile, docs/libraries.md). */

#include "heap.h"

unsigned int HeapLargestFree(void) {
    unsigned int best;
    HeapBlock *b;
    HeapBlock *end;
    unsigned int flags;
    unsigned int size;

    best = 0;
    b = heap_first;
    end = (HeapBlock *)(_ramsize + 0x80000000);
    do {
        flags = b->size;
        size = flags & ~3;
        if (!(flags & HEAP_USED) && best < size) {
            best = size - 8;
        }
        b = (HeapBlock *)((char *)b + size);
    } while (!(flags & HEAP_LAST) && b < end);
    if (b > end) {
        best = 0;
    }
    return best;
}

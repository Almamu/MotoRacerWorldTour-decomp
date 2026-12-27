/* The heap: InitHeap (HEAP_INIT, which SNMAIN's __SN_ENTRY_POINT calls),
 * malloc and free. No SDK release has this allocator, and no signature knows
 * it; its realloc, the static copy it uses and the largest free block's size
 * stay asm (docs/libraries.md). Built with GCC 2.8.1's cc1 (Makefile). */

#include "heap.h"

void HEAP_INIT(void) {
    HEAP_MODE = 0;
    HEAP_FAILED = 0;
    HEAP_FIRST = __heapbase;
    __heapbase->size = __heapsize | HEAP_LAST;
    __heapbase->prev = 0;
    HEAP_STATS.end = _stacksize + __bsslen + (__bss & 0x1FFFFFFF) + 8;
    HEAP_STATS.total = __heapsize;
    HEAP_STATS.free = __heapsize;
    HEAP_STATS.used = 0;
    HEAP_STATS.allocs = 0;
    HEAP_STATS.free_blocks = 1;
}

void *HEAP_MALLOC(unsigned int n) {
    void *ret = 0;
    HeapBlock *b;
    HeapBlock *next;
    HeapBlock *nb;
    unsigned int flags;
    unsigned int size;
    unsigned int bits;
    int from_end;

    if (n != 0) {
        n = ((n + 7) & ~7) + 8;
        b = HEAP_FIRST;
        from_end = 0;
        if ((unsigned int)(HEAP_MODE - 1) < 2) {
            while ((flags = b->size) & HEAP_LAST) {
                size = flags & ~3;
                b = (HeapBlock *)((char *)b + size);
            }
            from_end = 1;
        }
        for (;;) {
            flags = b->size;
            size = flags & ~3;
            next = (HeapBlock *)((char *)b + size);
            if (!(flags & HEAP_USED) && size >= n) {
                HEAP_STATS.free -= n;
                HEAP_STATS.used += n;
                HEAP_STATS.allocs++;
                if (n == size) {
                    b->size = flags | HEAP_USED;
                    HEAP_STATS.free_blocks--;
                } else if (from_end) {
                    size -= n;
                    nb = (HeapBlock *)((char *)b + size);
                    b->size = size;
                    bits = (flags & HEAP_LAST) | HEAP_USED;
                    nb->prev = b;
                    nb->size = n | bits;
                    if (!(flags & HEAP_LAST)) {
                        next->prev = nb;
                    }
                    b = nb;
                } else {
                    nb = (HeapBlock *)((char *)b + n);
                    b->size = n | HEAP_USED;
                    nb->size = flags - n;
                    nb->prev = b;
                    if (!(flags & HEAP_LAST)) {
                        next->prev = nb;
                    }
                }
                ret = b + 1;
                break;
            }
            if (from_end) {
                b = b->prev;
                if (b == 0) {
                    flags = 1;
                }
            }
            b = next;
            if (flags & HEAP_LAST) {
                break;
            }
        }
    }
    if (HEAP_MODE == 1) {
        HEAP_MODE = 0;
    }
    HEAP_PEAKS();
    if (ret == 0 && HEAP_FAILED != 0) {
        HEAP_FAILED();
    }
    return ret;
}

int HEAP_FREE(void *p) {
    HeapBlock *b;
    HeapBlock *prev;
    unsigned int flags;
    unsigned int size;

    b = p;
    if (b != 0) {
        b--;
        flags = b->size;
        size = flags & ~HEAP_USED;
        HEAP_STATS.free += size;
        HEAP_STATS.used -= size;
        HEAP_STATS.allocs--;
        HEAP_STATS.free_blocks++;
        if (!(flags & HEAP_LAST)) {
            flags = ((HeapBlock *)((char *)b + size))->size;
            if (!(flags & HEAP_USED)) {
                size += flags;
                if (!(flags & HEAP_LAST)) {
                    ((HeapBlock *)((char *)b + size))->prev = b;
                }
                HEAP_STATS.free_blocks--;
            }
        }
        prev = b->prev;
        b->size = size;
        if (prev != 0) {
            flags = prev->size;
            if (!(flags & HEAP_USED)) {
                if (!(size & HEAP_LAST)) {
                    ((HeapBlock *)((char *)b + size))->prev = prev;
                }
                prev->size = size + flags;
                HEAP_STATS.free_blocks--;
            }
        }
    }
    HEAP_PEAKS();
    return 1;
}

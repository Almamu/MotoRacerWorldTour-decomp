/* The heap: InitHeap (HEAP_INIT, which SNMAIN's __SN_ENTRY_POINT calls),
 * malloc, free, and realloc with the static copy it uses. No SDK release
 * has this allocator, and no signature knows it (docs/libraries.md). Built
 * with GCC 2.8.1's cc1 (Makefile); calloc and the largest free block's size
 * are objects of their own. */

#define HEAP_DEFINE /* its data (heap.h) */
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

/* The copy of a block's words, for realloc. The words are counted the
 * same way in both arms of a test of dst (never null): the arms are merged
 * only after register allocation, which keeps the two shifts apart (one
 * shift of 4 otherwise) and the pointers in their argument registers. The
 * words go through two locals, two at a time. */
static void HEAP_COPY(unsigned int *dst, unsigned int *src, unsigned int size) {
    unsigned int rest;
    unsigned int a;
    unsigned int b;

    if (dst != 0) {
        size -= 8;
        size >>= 2;
        rest = size & 3;
        size >>= 2;
    } else {
        size -= 8;
        size >>= 2;
        rest = size & 3;
        size >>= 2;
    }
    while (size != 0) {
        a = src[0];
        b = src[1];
        dst[0] = a;
        dst[1] = b;
        a = src[2];
        b = src[3];
        dst[2] = a;
        dst[3] = b;
        dst += 4;
        src += 4;
        size--;
    }
    while (rest != 0) {
        *dst++ = *src++;
        rest--;
    }
}

/* The request is copied (len, which the last malloc uses) after the
 * pointer; the grown block's size goes back into the request's argument
 * (n), and the new block is the one returned when it moves. */
void *HEAP_REALLOC(void *p, unsigned int n) {
    HeapBlock *b;
    HeapBlock *next;
    HeapBlock *nb;
    unsigned int len;
    unsigned int flags;
    unsigned int size;
    unsigned int need;
    unsigned int nsize;

    b = p;
    len = n;
    if (b == 0) {
        return HEAP_MALLOC(len);
    }
    if (len == 0) {
        HEAP_FREE(b);
        return 0;
    }
    b--;
    flags = b->size;
    need = ((len + 7) & ~7) + 8;
    size = flags & ~3;
    next = (HeapBlock *)((char *)b + size);
    if (size >= need) {
        if (need != size) {
            HEAP_STATS.allocs++;
            HEAP_PEAKS();
            nb = (HeapBlock *)((char *)b + need);
            b->size = need | HEAP_USED;
            nb->size = flags - need;
            nb->prev = b;
            if (!(flags & HEAP_LAST)) {
                next->prev = nb;
            }
            HEAP_FREE(nb + 1);
        }
        return b + 1;
    }
    if (!(flags & HEAP_LAST)) {
        flags = next->size;
        if (!(flags & HEAP_USED)) {
            nsize = flags & ~3;
            if ((n = nsize + size) >= need) {
                next = (HeapBlock *)((char *)next + nsize);
                flags += size;
                HEAP_STATS.free -= need - size;
                HEAP_STATS.used += need - size;
                if (n == need) {
                    b->size = flags | HEAP_USED;
                    if (!(flags & HEAP_LAST)) {
                        next->prev = b;
                    }
                } else {
                    HEAP_STATS.free_blocks++;
                    nb = (HeapBlock *)((char *)b + need);
                    b->size = need | HEAP_USED;
                    nb->size = flags - need;
                    nb->prev = b;
                    if (!(flags & HEAP_LAST)) {
                        next->prev = nb;
                    }
                }
                HEAP_PEAKS();
                return b + 1;
            }
        }
    }
    nb = HEAP_MALLOC(len);
    if (nb != 0) {
        b++;
        HEAP_COPY((unsigned int *)nb, (unsigned int *)b, size);
        HEAP_FREE(b);
    }
    return nb;
}

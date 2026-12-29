/* The heap: InitHeap (InitHeap, which SNMAIN's __SN_ENTRY_POINT calls),
 * malloc, free, and realloc with the static copy it uses. No SDK release
 * has this allocator, and no signature knows it (docs/libraries.md). Built
 * with GCC 2.8.1's cc1 (Makefile); calloc and the largest free block's size
 * are objects of their own. */

#include "heap.h"

void InitHeap(void) {
    heap_mode = 0;
    heap_failed = 0;
    heap_first = __heapbase;
    __heapbase->size = __heapsize | HEAP_LAST;
    __heapbase->prev = 0;
    heap_stats.end = _stacksize + __bsslen + (__bss & 0x1FFFFFFF) + 8;
    heap_stats.total = __heapsize;
    heap_stats.free = __heapsize;
    heap_stats.used = 0;
    heap_stats.allocs = 0;
    heap_stats.free_blocks = 1;
}

void *malloc(unsigned int n) {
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
        b = heap_first;
        from_end = 0;
        if ((unsigned int)(heap_mode - 1) < 2) {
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
                heap_stats.free -= n;
                heap_stats.used += n;
                heap_stats.allocs++;
                if (n == size) {
                    b->size = flags | HEAP_USED;
                    heap_stats.free_blocks--;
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
    if (heap_mode == 1) {
        heap_mode = 0;
    }
    heap_peaks();
    if (ret == 0 && heap_failed != 0) {
        heap_failed();
    }
    return ret;
}

int free(void *p) {
    HeapBlock *b;
    HeapBlock *prev;
    unsigned int flags;
    unsigned int size;

    b = p;
    if (b != 0) {
        b--;
        flags = b->size;
        size = flags & ~HEAP_USED;
        heap_stats.free += size;
        heap_stats.used -= size;
        heap_stats.allocs--;
        heap_stats.free_blocks++;
        if (!(flags & HEAP_LAST)) {
            flags = ((HeapBlock *)((char *)b + size))->size;
            if (!(flags & HEAP_USED)) {
                size += flags;
                if (!(flags & HEAP_LAST)) {
                    ((HeapBlock *)((char *)b + size))->prev = b;
                }
                heap_stats.free_blocks--;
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
                heap_stats.free_blocks--;
            }
        }
    }
    heap_peaks();
    return 1;
}

/* The copy of a block's words, for realloc. The words are counted the
 * same way in both arms of a test of dst (never null): the arms are merged
 * only after register allocation, which keeps the two shifts apart (one
 * shift of 4 otherwise) and the pointers in their argument registers. The
 * words go through two locals, two at a time. */
static void HeapCopyBlock(unsigned int *dst, unsigned int *src, unsigned int size) {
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
void *realloc(void *p, unsigned int n) {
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
        return malloc(len);
    }
    if (len == 0) {
        free(b);
        return 0;
    }
    b--;
    flags = b->size;
    need = ((len + 7) & ~7) + 8;
    size = flags & ~3;
    next = (HeapBlock *)((char *)b + size);
    if (size >= need) {
        if (need != size) {
            heap_stats.allocs++;
            heap_peaks();
            nb = (HeapBlock *)((char *)b + need);
            b->size = need | HEAP_USED;
            nb->size = flags - need;
            nb->prev = b;
            if (!(flags & HEAP_LAST)) {
                next->prev = nb;
            }
            free(nb + 1);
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
                heap_stats.free -= need - size;
                heap_stats.used += need - size;
                if (n == need) {
                    b->size = flags | HEAP_USED;
                    if (!(flags & HEAP_LAST)) {
                        next->prev = b;
                    }
                } else {
                    heap_stats.free_blocks++;
                    nb = (HeapBlock *)((char *)b + need);
                    b->size = need | HEAP_USED;
                    nb->size = flags - need;
                    nb->prev = b;
                    if (!(flags & HEAP_LAST)) {
                        next->prev = nb;
                    }
                }
                heap_peaks();
                return b + 1;
            }
        }
    }
    nb = malloc(len);
    if (nb != 0) {
        b++;
        HeapCopyBlock((unsigned int *)nb, (unsigned int *)b, size);
        free(b);
    }
    return nb;
}

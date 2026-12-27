/* The heap's blocks and statistics (lib/psyq/src/heap/). Each block starts
 * with an 8-byte header: the block before it and its size (header
 * included) with two flags, 1 used and 2 the last. The module that includes
 * this names the data (HEAP_MODE, HEAP_FAILED, HEAP_FIRST, HEAP_STATS, and
 * libsn's __heapbase, ...) and the functions without a name. */

#define HEAP_USED 1
#define HEAP_LAST 2

typedef struct HeapBlock {
    struct HeapBlock *prev;
    unsigned int size;
} HeapBlock;

typedef struct {
    unsigned int end;
    unsigned int total;
    unsigned int used;
    unsigned int free;
    unsigned int allocs;
    unsigned int free_blocks;
    unsigned int max_used;
    unsigned int max_free_blocks;
    unsigned int max_allocs;
} HeapStats;

/* The heap's data, in .bss in this order (the boot executable's
 * 0x801CFD80-0x801CFDB8, the game's 0x800DE6E8-0x800DE720), which heap.c
 * defines (HEAP_DEFINE). HEAP_FIRST and HEAP_STATS are each followed by a word
 * nothing reads. GCC 2.8.1 writes a global without an initializer as a
 * common symbol, which ld allocates elsewhere (in .sbss up to 8 bytes, else
 * after every object's .bss); in .bss, each is where it's defined. GCC 2.8.1
 * takes the section only from a variable's first declaration. */
#ifdef HEAP_DEFINE
#define HEAP_DATA(decl) decl __attribute__((section(".bss")))
#else
#define HEAP_DATA(decl) extern decl
#endif
HEAP_DATA(int HEAP_MODE);
HEAP_DATA(void (*HEAP_FAILED)(void));
HEAP_DATA(HeapBlock *HEAP_FIRST);
HEAP_DATA(int HEAP_UNUSED1);
HEAP_DATA(HeapStats HEAP_STATS);
HEAP_DATA(int HEAP_UNUSED2);

extern HeapBlock *__heapbase;
extern unsigned int __heapsize;
extern unsigned int __bss;
extern unsigned int __bsslen;
extern unsigned int _ramsize;
extern unsigned int _stacksize;

void *HEAP_MALLOC(unsigned int n);
int HEAP_FREE(void *p);

/* The peaks, after each change. A block, not do { } while (0): GCC 2.8.1
 * allocates registers differently around that loop. */
#define HEAP_PEAK(peak, now) peak = peak > now ? peak : now
#define HEAP_PEAKS() \
    { \
        HEAP_PEAK(HEAP_STATS.max_used, HEAP_STATS.used); \
        HEAP_PEAK(HEAP_STATS.max_free_blocks, HEAP_STATS.free_blocks); \
        HEAP_PEAK(HEAP_STATS.max_allocs, HEAP_STATS.allocs); \
    }

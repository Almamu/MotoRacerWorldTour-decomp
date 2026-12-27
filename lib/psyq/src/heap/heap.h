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

extern int HEAP_MODE;
extern void (*HEAP_FAILED)(void);
extern HeapBlock *HEAP_FIRST;
extern HeapStats HEAP_STATS;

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

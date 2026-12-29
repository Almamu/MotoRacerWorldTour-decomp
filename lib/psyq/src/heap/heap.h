/* The heap's blocks and statistics (lib/psyq/src/heap/). Each block starts
 * with an 8-byte header: the block before it and its size (header
 * included) with two flags, 1 used and 2 the last. */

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

/* The heap's data (the boot executable's 0x801CFD80-0x801CFDB8, the game's
 * 0x800DE6E8-0x800DE720): commons, which psylink allocated right after the
 * heap's object, in this order (heap_comm.s); heap_first and heap_stats
 * are each followed by a word nothing reads. */
extern int heap_mode;
extern void (*heap_failed)(void);
extern HeapBlock *heap_first;
extern int heap_unused1;
extern HeapStats heap_stats;
extern int heap_unused2;

extern HeapBlock *__heapbase;
extern unsigned int __heapsize;
extern unsigned int __bss;
extern unsigned int __bsslen;
extern unsigned int _ramsize;
extern unsigned int _stacksize;

void *malloc(unsigned int n);
int free(void *p);

/* The peaks, after each change. */
static inline void heap_peaks(void) {
    heap_stats.max_used = heap_stats.max_used > heap_stats.used ? heap_stats.max_used : heap_stats.used;
    heap_stats.max_free_blocks =
        heap_stats.max_free_blocks > heap_stats.free_blocks ? heap_stats.max_free_blocks : heap_stats.free_blocks;
    heap_stats.max_allocs = heap_stats.max_allocs > heap_stats.allocs ? heap_stats.max_allocs : heap_stats.allocs;
}

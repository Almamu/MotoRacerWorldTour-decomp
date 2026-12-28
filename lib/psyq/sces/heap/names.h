/* The heap's data and functions (lib/psyq/src/heap/), the boot executable's
 * names. */

#define HEAP_MODE D_801CFD80
#define HEAP_FAILED D_801CFD84
#define HEAP_FIRST D_801CFD88
#define HEAP_UNUSED1 D_801CFD8C
#define HEAP_UNUSED2 D_801CFDB4
#define HEAP_STATS D_801CFD90
#define HEAP_INIT InitHeap
#define HEAP_MALLOC malloc
#define HEAP_FREE free
#define HEAP_LARGEST HeapLargestFree
#define HEAP_COPY HeapCopyBlock
#define HEAP_REALLOC realloc

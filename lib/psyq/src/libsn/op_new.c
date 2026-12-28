/* libsn _OP_NEW: operator new, __builtin_new (libgcc's, as Sony's libsn has
 * it): malloc, calling __new_handler until it succeeds. Written here from the
 * SDK object's disassembly. Unlike libsn's other modules it was assembled
 * ASPSX's way (its li an ori, its epilogue's loads not moved into the jr's
 * delay slot): Sony's cc1, then maspsx and GNU as (MODULE_MASPSX, Makefile). */

typedef unsigned int size_t;
typedef void (*vfp)(void);

extern vfp __new_handler;
void *malloc(size_t size);

void *__builtin_new(size_t sz) {
    void *p;

    if (sz == 0) {
        sz = 1;
    }
    p = malloc(sz);
    while (p == 0) {
        (*__new_handler)();
        p = malloc(sz);
    }
    return p;
}

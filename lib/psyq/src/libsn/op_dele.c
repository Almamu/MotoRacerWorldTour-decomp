/* libsn _OP_DELE: operator delete, __builtin_delete (libgcc's, as Sony's libsn has it). Written here from
 * the SDK object's disassembly; it comes out the same with Sony's GNU
 * toolchain. */

void free(void *p);

void __builtin_delete(void *p) {
    if (p) {
        free(p);
    }
}

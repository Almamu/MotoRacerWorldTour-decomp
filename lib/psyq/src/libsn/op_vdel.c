/* libsn _OP_VDEL: operator delete[], __builtin_vec_delete (libgcc's, as Sony's libsn has it). Written here from
 * the SDK object's disassembly; it comes out the same with Sony's GNU
 * toolchain. */

void __builtin_delete(void *p);

void __builtin_vec_delete(void *p) {
    __builtin_delete(p);
}

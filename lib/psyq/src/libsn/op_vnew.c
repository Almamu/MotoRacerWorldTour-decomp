/* libsn _OP_VNEW: operator new[], __builtin_vec_new (libgcc's, as Sony's libsn has it). Written here from
 * the SDK object's disassembly; it comes out the same with Sony's GNU
 * toolchain. */

void *__builtin_new(unsigned int sz);

void *__builtin_vec_new(unsigned int sz) {
    return __builtin_new(sz);
}

/* libsn _NEW_HAN: __default_new_handler, what operator new calls when
 * malloc fails, until it doesn't (libgcc's, as Sony's libsn has it). Written here from
 * the SDK object's disassembly; it comes out the same with Sony's GNU
 * toolchain. */

void _exit(int status);

/* The executables' module has no set_new_handler (the releases' starts with
 * it), and its __new_handler, the pointer to this, is still in the data
 * disassembly. */
void __default_new_handler(void) {
    _exit(-1);
}

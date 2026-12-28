/* libsn _NEW_HAN: __default_new_handler, what operator new calls when
 * malloc fails, until it doesn't (libgcc's, as Sony's libsn has it), and
 * __new_handler, the pointer to it. Written here from the SDK object's
 * disassembly; it comes out the same with Sony's GNU toolchain. */

typedef void (*vfp)(void);

void _exit(int status);
void __default_new_handler(void);

/* Small data in Sony's object (.sdata: this module is built with -G8,
 * Makefile), which psylink put after every other object's: the end of the
 * game's small data, the end of the boot executable's .data (it has no
 * other). */
vfp __new_handler = __default_new_handler;

/* The executables' module has no set_new_handler (the releases' starts with
 * it). */
void __default_new_handler(void) {
    _exit(-1);
}

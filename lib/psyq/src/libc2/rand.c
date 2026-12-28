/* libc2 RAND: rand, a linear congruential generator, and its seed (.bss).
 * The executables' module has no srand (the release's has it after rand).
 * Written here from the SDK object's disassembly; its .bss is padded to 16
 * bytes by MODULE_PAD_BSS. */

static long next;

int rand(void) {
    next = next * 1103515245 + 12345;
    return ((unsigned long)next >> 16) & 0x7FFF;
}

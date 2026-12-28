/* The padding at the end of a Sony module's sections. The releases' objects
 * have each section padded to a multiple of 16 bytes (zeros: nops in .text),
 * and the executables have that padding where the module ends; cc1 and as
 * don't write it. SDK_PAD(".text", 8) at the end of a module's C adds 8 bytes
 * to its .text (or ".data", ".rodata"). It's a count, not
 * an alignment: an executable's copy of a module can lack functions of the
 * release's, its padding still the one the release's offsets gave. */

#ifndef SDKPAD_H
#define SDKPAD_H

#define SDK_PAD(section, bytes)                                                \
  SDK_PAD_(section, bytes) /* bytes a macro too                                \
                            */
#define SDK_PAD_(section, bytes)                                               \
  __asm__("\t.section " section "\n\t.space " #bytes "\n\t.previous")

/* A module's common symbol (PsyQ's XBSS: a global without an initializer),
 * which psylink allocated itself, apart from the object, after the .bss of
 * the modules before it: SDK_XBSS(_spu_RQ, 20) defines it the way cc1 writes
 * a static without an initializer (.lcomm, as lays those out after the
 * section's other contents, in order), made global, so it's where the
 * executables have it (cc1 would write a common symbol, which ld allocates
 * after every object's .bss). The C declares it extern. as aligns one of 8
 * bytes or more to 8, of 4 to 7 to 4, of 2 or 3 to 2. */
#define SDK_XBSS(name, bytes)                                                  \
  __asm__("\t.globl " #name "\n\t.lcomm " #name ", " #bytes)

#endif

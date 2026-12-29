/* A Sony module's commons, which psylink allocated (docs/libraries.md,
 * "Commons"). */

#ifndef SDKPAD_H
#define SDKPAD_H

/* A module's common symbol (PsyQ's XBSS: a global without an initializer),
 * which psylink allocated itself, apart from the object, after its .bss
 * (and the .bss of the modules before it): SDK_XBSS(_spu_RQ, 20) defines it
 * in .bss's subsection 2, after the object's own .bss and its padding
 * (pad16.s), in the order they're given, so it's where the executables have
 * it (cc1 would write a common symbol, which ld allocates after every
 * object's .bss). The C declares it extern. Aligned as as aligns an .lcomm:
 * 8 bytes or more to 8, 4 to 7 to 4, 2 or 3 to 2. SDK_XBSS_GAP(8): bytes
 * after them that nothing names (commons of the release's that the
 * executables' code doesn't use). */
#define SDK_XBSS(name, bytes)                                                  \
  __asm__("\t.bss 2\n"                                                         \
          "\t.if " #bytes " >= 8\n\t.align 3\n"                                \
          "\t.else\n\t.if " #bytes " >= 4\n\t.align 2\n"                       \
          "\t.else\n\t.if " #bytes " >= 2\n\t.align 1\n"                       \
          "\t.endif\n\t.endif\n\t.endif\n"                                     \
          "\t.globl " #name "\n" #name ":\n\t.space " #bytes "\n\t.previous")
#define SDK_XBSS_GAP(bytes)                                                    \
  __asm__("\t.bss 2\n\t.space " #bytes "\n\t.previous")

#endif

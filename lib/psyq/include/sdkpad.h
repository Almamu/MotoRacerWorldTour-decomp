/* The padding at the end of a Sony module's sections. The releases' objects
 * have each section padded to a multiple of 16 bytes (zeros: nops in .text),
 * and the executables have that padding where the module ends; cc1 and as
 * don't write it. SDK_PAD(".text", 8) at the end of a module's C adds 8 bytes
 * to its .text (or ".data", ".rodata"). It's a count, not
 * an alignment: an executable's copy of a module can lack functions of the
 * release's, its padding still the one the release's offsets gave. */

#ifndef SDKPAD_H
#define SDKPAD_H

#define SDK_PAD(section, bytes) SDK_PAD_(section, bytes) /* bytes a macro too */
#define SDK_PAD_(section, bytes) __asm__("\t.section " section "\n\t.space " #bytes "\n\t.previous")

#endif

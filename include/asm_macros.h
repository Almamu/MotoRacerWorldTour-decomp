#ifndef ASM_MACROS_H
#define ASM_MACROS_H

/* The assembler macros every C object's asm can use: gte_macros.inc's GTE
 * instructions (inline_c.h's inline asm), and glabel and the like. Not for
 * m2c's or decomp-permuter's parsers, which don't take a top-level asm. */
#if !defined(M2CTX) && !defined(PERMUTER)
__asm__(".include \"include/labels.inc\"\n");
#endif

#endif /* ASM_MACROS_H */

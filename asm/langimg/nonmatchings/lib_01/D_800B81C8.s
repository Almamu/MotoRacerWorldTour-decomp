.section .rodata
/* libcd CDREAD.OBJ's .rdata ends in 12 zero bytes, which pad it to 16 (the
 * SDK's object has them too). The module's (lib/psyq/src/libcd/cdread.c)
 * hasn't them: the toolchain's as doesn't pad it. */
.align 2
    /* A69D8 800B81C8 */ .word 0x00000000
    /* A69DC 800B81CC */ .word 0x00000000
    /* A69E0 800B81D0 */ .word 0x00000000

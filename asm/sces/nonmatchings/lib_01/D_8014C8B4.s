.section .rodata
/* libcd CDREAD.OBJ's .rdata ends in 12 zero bytes, which pad it to 16 (the
 * SDK's object has them too). The module's (lib/psyq/src/libcd/cdread.c)
 * hasn't them: the toolchain's as doesn't pad it. */
.align 2
    /* 19D80 8014C8B4 */ .word 0x00000000
    /* 19D84 8014C8B8 */ .word 0x00000000
    /* 19D88 8014C8BC */ .word 0x00000000

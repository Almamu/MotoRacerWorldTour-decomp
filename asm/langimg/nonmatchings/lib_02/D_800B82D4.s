.section .rodata
/* libgpu's hexadecimal digits, which FONT reads (FONT_DIGITS,
 * lib/psyq/langimg/libgpu/font.c): splat has them with libetc INTR_DMA's
 * strings before them, which are C now (lib/psyq/src/libetc/intr_dma.c).
 * Hand-kept: splat doesn't write them. */
.align 2
dlabel D_800B82D4
    /* A6AE4 800B82D4 */ .asciz "0123456789ABCDEF"
.align 2
    /* A6AF8 800B82E8 */ .word 0x00000000
enddlabel D_800B82D4

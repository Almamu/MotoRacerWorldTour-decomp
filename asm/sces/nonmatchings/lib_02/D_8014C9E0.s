.section .rodata
/* libgpu's hexadecimal digits, which its .data points at (D_801BFBE4): splat
 * has them with libetc INTR_DMA's strings before them, which are C now
 * (lib/psyq/src/libetc/intr_dma.c). Hand-kept: splat doesn't write them. */
.align 2
dlabel D_8014C9E0
    /* 19EAC 8014C9E0 */ .asciz "0123456789ABCDEF"
.align 2
    /* 19EC0 8014C9F4 */ .word 0x00000000
enddlabel D_8014C9E0

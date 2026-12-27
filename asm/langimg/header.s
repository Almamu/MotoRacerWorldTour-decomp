/* LANGIMG.DAT's 16-byte header (hand-written, splat's hasm: it doesn't
 * overwrite this file), from the symbols so it follows the code
 * (docs/decomp.md, "Shifting"). The size is the image's, in whole 2 KB
 * sectors (linker/langimg/undefined_syms_manual.txt). */

.section .text, "ax"

    .word __SN_ENTRY_POINT  /* entry point */
    .word main_VRAM         /* load address */
    .word langimg_SIZE      /* size */
    .word 0x0009F720        /* unknown */

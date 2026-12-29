/* libspu's: commons (PsyQ's XBSS, tentative definitions in Sony's C), which
 * psylink allocated itself, apart from the objects, right after the .bss before (libpad WAITRC2's commons).
 * ld would allocate a common after every object's .bss, so the
 * executables' layout of them is written here, an object linked after
 * SPU (docs/libraries.md, "Commons"). */

	.bss
	.align	3
	.globl	_spu_RQ
_spu_RQ:
	.space	0x14
	.align	2
	.globl	SpuCommonError
SpuCommonError:
	.space	4
#if VERSION == 43
	.space	8	/* the game's 4.3 build: 8 bytes more that nothing names */
#endif

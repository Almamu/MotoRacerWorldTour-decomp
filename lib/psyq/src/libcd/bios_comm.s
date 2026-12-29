/* libcd BIOS's: commons (PsyQ's XBSS, tentative definitions in Sony's C), which
 * psylink allocated itself, apart from the objects, right after BIOS's .bss (Result and Alarm), then a word before ISO9660's 8-aligned .bss.
 * ld would allocate a common after every object's .bss, so the
 * executables' layout of them is written here, an object linked after
 * BIOS (docs/libraries.md, "Commons"). */

	.bss
	.align	2
	.globl	StMode
StMode:
	.space	4
	.space	4	/* nothing names it */

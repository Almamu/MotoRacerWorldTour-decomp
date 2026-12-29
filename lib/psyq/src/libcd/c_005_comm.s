/* libcd C_005's StFunc1 and StFunc2: commons (PsyQ's XBSS, tentative definitions in Sony's C), which
 * psylink allocated itself, apart from the objects, right after C_005's .bss.
 * ld would allocate a common after every object's .bss, so the
 * executables' layout of them is written here, an object linked after
 * C_005 (docs/libraries.md, "Commons"). */

	.bss
	.align	2
	.globl	StFunc1
StFunc1:
	.space	4
	.align	2
	.globl	StFunc2
StFunc2:
	.space	4

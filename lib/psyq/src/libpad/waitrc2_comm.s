/* libpad WAITRC2's: commons (PsyQ's XBSS, tentative definitions in Sony's C), which
 * psylink allocated itself, apart from the objects, right after the .bss of the modules before it (libpad PADPORTD's).
 * ld would allocate a common after every object's .bss, so the
 * executables' layout of them is written here, an object linked after
 * WAITRC2 (docs/libraries.md, "Commons"). */

	.bss
	.align	2
	.globl	_startTime
_startTime:
	.space	4
	.align	2
	.globl	_waitTime
_waitTime:
	.space	4

/* libgpu SYS's _que: a common (PsyQ's XBSS, a tentative definition in
 * Sony's C), which psylink allocated itself, apart from the object, right
 * after SYS's .bss. ld would allocate a common after every object's .bss,
 * so the executables' layout of it is written here, an object linked after
 * SYS (docs/libraries.md, "Commons"). */

	.bss
	.align	3
	.globl	_que
_que:
	.space	0x1800

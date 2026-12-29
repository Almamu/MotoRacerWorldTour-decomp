/* The heap's data (heap.h): commons in the developers' C, which psylink
 * allocated itself, apart from the objects, right after the heap's object
 * (its .bss: the boot executable's 0x801CFD80-0x801CFDB8, the game's
 * 0x800DE6E8-0x800DE720). ld would allocate a common after every object's
 * .bss, so the executables' layout of them is written here, an object linked
 * after the heap (docs/libraries.md, "Commons"). */

	.bss
	.align	2
	.globl	heap_mode
heap_mode:
	.space	4
	.globl	heap_failed
heap_failed:
	.space	4
	.globl	heap_first
heap_first:
	.space	4
	.globl	heap_unused1
heap_unused1:
	.space	4
	.globl	heap_stats
heap_stats:
	.space	0x24
	.globl	heap_unused2
heap_unused2:
	.space	4

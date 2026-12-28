/* libapi A36: EnterCriticalSection, syscall 1 (disables the interrupts).
 *
 * Adapted from psy-q-decomp's src/api/mips/a36.s
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the padding to 16 bytes (the nop in the j's delay slot). */

	.set	noreorder
	.set	noat
	.globl	EnterCriticalSection
	.text
EnterCriticalSection:
	addiu	$4, $0, 1
	syscall
	j	$31
	.align	4	/* the object's .text is padded to 16 bytes */

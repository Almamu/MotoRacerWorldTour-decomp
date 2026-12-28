/* libcard END: _ExitCard, which puts the BIOS's card vector back, and the
 * return address it keeps (.bss).
 *
 * Adapted from psy-q-decomp's src/card/gnu/end.s (4.1's; 4.3's is the same)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the padding to 16 bytes. */

	.set	noreorder
	.set	noat
	.globl	_ExitCard
	.lcomm	store, 16
	.text
_ExitCard:
	.set	at
	sw	$31, store
	.set	noat
	jal	EnterCriticalSection
	nop
	addiu	$9, $0, 86
	addiu	$10, $0, 176
	jalr	$10
	nop
	lw	$2, 24($2)
	la	$10, _clr_vector
	la	$9, _c_vend
1:
	lw	$3, 0($10)
	nop
	sw	$3, 112($2)
	addiu	$10, $10, 4
	bne	$10, $9, 1b
	addiu	$2, $2, 4
	jal	FlushCache
	nop
	jal	ExitCriticalSection
	nop
	lw	$31, store
	nop
	jr	$31
	nop
_clr_vector:
	nop
	nop
	nop
_c_vend:
	/* the object's .text is padded to 16 bytes (an .align here would move
	 * _c_vend: as aligns the label before it) */
	.space	4

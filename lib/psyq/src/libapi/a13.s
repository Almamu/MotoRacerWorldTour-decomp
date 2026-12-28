/* libapi A13: DisableEvent, the BIOS's B0h call 0Dh (the
 * table's address in $10, the call's number in $9).
 *
 * Adapted from psy-q-decomp's src/api/mips/a13.s
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the padding to 16 bytes. */

	.set	noreorder
	.set	noat
	.globl	DisableEvent
	.text
DisableEvent:
	addiu	$10, $0, 176
	j	$10
	addiu	$9, $0, 13
	.align	4	/* the object's .text is padded to 16 bytes */

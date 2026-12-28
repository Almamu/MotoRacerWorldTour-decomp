/* libcard C171: _card_info, the BIOS's A0h call ABh (the
 * table's address in $10, the call's number in $9).
 *
 * Adapted from psy-q-decomp's src/card/mips/c171.s
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the padding to 16 bytes. */

	.set	noreorder
	.set	noat
	.globl	_card_info
	.text
_card_info:
	addiu	$10, $0, 160
	j	$10
	addiu	$9, $0, 171
	.align	4	/* the object's .text is padded to 16 bytes */

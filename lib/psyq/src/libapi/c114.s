/* libapi C114: _96_remove, the BIOS's A0h call 72h, after the module's
 * version stamp (Ps, the version: 4.3's in the game, 4.4's in the boot
 * executable).
 *
 * Adapted from psy-q-decomp's src/api/gnu/c114.s
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: 4.4's stamp, the padding to 16 bytes. */

	.set	noreorder
	.set	noat
	.globl	_96_remove
	.text
#if VERSION >= 44
	.word	0x00007350
	.word	0x00440000
#else
	.word	0x25007350
	.word	0x0043529b
#endif
_96_remove:
	addiu	$10, $0, 160
	j	$10
	addiu	$9, $0, 114
	.align	4	/* the object's .text is padded to 16 bytes */

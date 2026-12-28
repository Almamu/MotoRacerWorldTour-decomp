/* libgte REG13: SetGeomScreen, the projection's distance (the GTE's H
 * register, control register 26).
 *
 * Adapted from psy-q-decomp's src/gte/mips/reg13.s
 * (https://github.com/sozud/psy-q-decomp), which is Copyright (c) 2024 the
 * psy-q-decomp contributors, MIT licence (lib/psyq/LICENSES/psy-q-decomp.txt).
 * Changes: the padding to 16 bytes. */

	.set	noreorder
	.set	noat
	.globl	SetGeomScreen
	.text
SetGeomScreen:
	ctc2	$4, $26
	j	$31
	.align	4	/* the object's .text is padded to 16 bytes */

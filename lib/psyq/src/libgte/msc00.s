/* libgte MSC00: InitGeom, which patches the BIOS's exception handler for
 * the GTE (_patch_gte), enables the coprocessor and sets its default
 * registers; the return address it keeps around the call (SAVERA, .data).
 *
 * Adapted from psy-q-decomp's src/gte/gnu/msc00.s
 * (https://github.com/sozud/psy-q-decomp), which is Copyright (c) 2024 the
 * psy-q-decomp contributors, MIT licence (lib/psyq/LICENSES/psy-q-decomp.txt).
 * Changes: 4.4's version stamp, the padding to 16 bytes. */

	.set	noreorder
	.set	noat
	.globl	InitGeom
	.text
#if VERSION == 41
	.word	0x19097350
	.word	0x004162b3
#elif VERSION == 43
	.word	0x25097350
	.word	0x0043539b
#elif VERSION == 44
	.word	0x00097350
	.word	0x00440000
#else
	.word	0x00097350
	.word	0x00460000
#endif
InitGeom:
	.set	at
	sw	$31, SAVERA
	.set	noat
	jal	_patch_gte
	nop
	lw	$31, SAVERA
	nop
	mfc0	$2, $12
	lui	$3, 0x4000
	or	$2, $2, $3
	mtc0	$2, $12
	nop
	addiu	$8, $0, 341
	ctc2	$8, $29
	nop
	addiu	$8, $0, 256
	ctc2	$8, $30
	nop
	addiu	$8, $0, 1000
	ctc2	$8, $26
	nop
	addiu	$8, $0, -4194
	ctc2	$8, $27
	nop
	lui	$8, 0x140
	ctc2	$8, $28
	nop
	ctc2	$0, $24
	ctc2	$0, $25
	nop
	j	$31
	.align	4	/* the object's .text is padded to 16 bytes */
	.data
SAVERA:
	.byte	0x0
	.align	4	/* and its .data */

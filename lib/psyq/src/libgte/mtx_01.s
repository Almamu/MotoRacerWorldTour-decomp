/* libgte MTX_01: ApplyRotMatrixLV, the rotation matrix times a long vector
 * (v1 = RT * v0, 32-bit components). Each component is split into its high
 * part (>> 15) and its low 15 bits, both rotated by the GTE (MVMVA), the
 * high part's product shifted back (<< 3, the first without the 12-bit
 * shift) and added. Sony's assembly; no source has it: written here from the
 * SDK object's disassembly. */

	.set	noreorder
	.set	noat
	.globl	ApplyRotMatrixLV
	.text
ApplyRotMatrixLV:
	lw	$8, 0($4)
	lw	$9, 4($4)
	lw	$10, 8($4)
	bgez	$8, 1f
	nop
	negu	$8, $8
	sra	$11, $8, 15
	negu	$11, $11
	andi	$8, $8, 0x7fff
	b	2f
	negu	$8, $8
1:	sra	$11, $8, 15
	andi	$8, $8, 0x7fff
2:	bgez	$9, 1f
	nop
	negu	$9, $9
	sra	$12, $9, 15
	negu	$12, $12
	andi	$9, $9, 0x7fff
	b	2f
	negu	$9, $9
1:	sra	$12, $9, 15
	andi	$9, $9, 0x7fff
2:	bgez	$10, 1f
	nop
	negu	$10, $10
	sra	$13, $10, 15
	negu	$13, $13
	andi	$10, $10, 0x7fff
	b	2f
	negu	$10, $10
1:	sra	$13, $10, 15
	andi	$10, $10, 0x7fff
2:	mtc2	$11, $9		/* IR1-IR3: the high parts */
	mtc2	$12, $10
	mtc2	$13, $11
	nop
	.word	0x4a41e012	/* MVMVA sf=0, RT * IR, no translation */
	mfc2	$11, $25	/* MAC1-MAC3 */
	mfc2	$12, $26
	mfc2	$13, $27
	mtc2	$8, $9		/* the low parts */
	mtc2	$9, $10
	mtc2	$10, $11
	nop
	.word	0x4a49e012	/* MVMVA sf=1, RT * IR, no translation */
	bgez	$11, 1f
	nop
	negu	$11, $11
	sll	$11, $11, 3
	b	2f
	negu	$11, $11
1:	sll	$11, $11, 3
2:	bgez	$12, 1f
	nop
	negu	$12, $12
	sll	$12, $12, 3
	b	2f
	negu	$12, $12
1:	sll	$12, $12, 3
2:	bgez	$13, 1f
	nop
	negu	$13, $13
	sll	$13, $13, 3
	b	2f
	negu	$13, $13
1:	sll	$13, $13, 3
2:	mfc2	$8, $25
	mfc2	$9, $26
	mfc2	$10, $27
	addu	$8, $8, $11
	addu	$9, $9, $12
	addu	$10, $10, $13
	sw	$8, 0($5)
	sw	$9, 4($5)
	sw	$10, 8($5)
	j	$31
	move	$2, $5
	.align	4	/* the object's .text is padded to 16 bytes */

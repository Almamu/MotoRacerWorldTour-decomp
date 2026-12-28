/* libapi A39: SetSp, sets the stack pointer and returns the old one. */

	.set	noreorder
	.set	noat
	.globl	SetSp
	.text
SetSp:
	addu	$2, $29, $0
	j	$31
	addu	$29, $4, $0
	.align	4	/* the object's .text is padded to 16 bytes */

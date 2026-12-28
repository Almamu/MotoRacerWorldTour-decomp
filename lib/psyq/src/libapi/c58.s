/* libapi C58: _exit, the BIOS's A0h call 3Ah (the
 * table's address in $10, the call's number in $9). */

	.set	noreorder
	.set	noat
	.globl	_exit
	.text
_exit:
	addiu	$10, $0, 160
	j	$10
	addiu	$9, $0, 58
	.align	4	/* the object's .text is padded to 16 bytes */

/* libcard A79: _card_read, the BIOS's B0h call 4Fh (the
 * table's address in $10, the call's number in $9). psy-q-decomp hasn't this
 * one: written as its other stubs, from the SDK's object. */

	.set	noreorder
	.set	noat
	.globl	_card_read
	.text
_card_read:
	addiu	$10, $0, 176
	j	$10
	addiu	$9, $0, 79
	.align	4	/* the object's .text is padded to 16 bytes */

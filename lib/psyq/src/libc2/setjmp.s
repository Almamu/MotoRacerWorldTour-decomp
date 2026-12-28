/* libc2 SETJMP: setjmp, Sony's assembly: saves $ra, $sp, $fp, $s0-$s7 and
 * $gp in the buffer and returns 0. The executables' module has no longjmp
 * (the releases' has it after). Written here from the SDK object's
 * disassembly. */

	.set	noreorder
	.set	noat
	.globl	setjmp
	.text
setjmp:
	sw	$31, 0($4)
	sw	$28, 44($4)
	sw	$29, 4($4)
	sw	$30, 8($4)
	sw	$16, 12($4)
	sw	$17, 16($4)
	sw	$18, 20($4)
	sw	$19, 24($4)
	sw	$20, 28($4)
	sw	$21, 32($4)
	sw	$22, 36($4)
	sw	$23, 40($4)
	addu	$2, $0, $0
	j	$31
	nop

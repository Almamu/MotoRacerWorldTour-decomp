/* libsn SNMAIN: the program's entry point, __SN_ENTRY_POINT (clears the
 * small and large .bss, sets the stack at the top of the RAM, gives the heap
 * what's between the end of the program and the stack, sets $gp and calls
 * InitHeap, then main), and __main (main's first call, as g++ makes it:
 * the global constructors, once). The executables lack the release's
 * __do_global_dtors.
 *
 * Sony's assembly; no source has it: written here from the SDK object's
 * disassembly (LIBSN.LIB, 4.3 and 4.4) and the executables'. Its __main sets
 * its flag with an addiu where the releases' have an ori.
 *
 * The section bounds and sizes it keeps (and the constructors' count) are
 * psylink's, computed from the program's sections: here ld's own symbols
 * (__bss_start, _end, _fdata) where ld has them, and for a section's start
 * or size, or a difference, which ELF relocations can't express, symbols
 * the link defines from ld's (PSYQ_LDSYMS in the Makefile). The module
 * including this one names InitHeap, _ramsize and _stacksize as the
 * executable has them. */

	.set	noreorder
	.set	noat
	.globl	__SN_ENTRY_POINT
	.globl	__main
	.globl	__heapbase
	.globl	__heapsize
	.globl	__text
	.globl	__textlen
	.globl	__data
	.globl	__datalen
	.globl	__bss
	.globl	__bsslen

	.text
__SN_ENTRY_POINT:
	la	$2, __bss_start	/* clear .sbss and .bss */
	la	$3, _end
1:
	sw	$0, 0($2)
	addiu	$2, $2, 4
	sltu	$1, $2, $3
	bne	$1, $0, 1b
	nop
	lw	$2, _ramsize		/* the stack at the top of the RAM */
	nop
	addi	$2, $2, -8
	lui	$8, 0x8000
	or	$29, $2, $8
	la	$4, _end		/* the heap: the end of the program to the stack */
	sll	$4, $4, 3
	srl	$4, $4, 3
	lw	$3, _stacksize
	nop
	subu	$5, $2, $3
	subu	$5, $5, $4
	.set	at
	sw	$5, __heapsize
	.set	noat
	or	$4, $4, $8
	.set	at
	sw	$4, __heapbase
	sw	$31, ra_save
	.set	noat
	la	$28, __psyq_sdata_start
	addu	$30, $29, $0
	jal	InitHeap
	addi	$4, $4, 4
	lw	$31, ra_save
	nop
	jal	main
	nop
	.word	0x0000004d	/* break 0, 1 (main never returns); this as takes one code */

__main:
	lw	$8, ctors_done
	addiu	$29, $29, -16
	sw	$16, 4($29)
	sw	$17, 8($29)
	sw	$31, 12($29)
	bne	$8, $0, 3f
	addiu	$8, $0, 1
	.set	at
	sw	$8, ctors_done
	.set	noat
	la	$16, __CTOR_LIST__	/* each global constructor, in order */
	la	$17, __psyq_ctors_count
	beq	$17, $0, 3f
	nop
2:
	lw	$8, 0($16)
	addiu	$16, $16, 4
	jalr	$8
	addiu	$17, $17, -1
	bne	$17, $0, 2b
	nop
3:
	lw	$31, 12($29)
	lw	$17, 8($29)
	lw	$16, 4($29)
	addiu	$29, $29, 16
	jr	$31
	nop

	.data
ctors_done:
	.word	0
__heapbase:
	.word	0
__heapsize:
	.word	0
__text:
	.word	__psyq_text_start
__textlen:
	.word	__psyq_text_len
__data:
	.word	_fdata
__datalen:
	.word	__psyq_data_len
__bss:
	.word	__psyq_bss_start
__bsslen:
	.word	__psyq_bss_len

	.section .sbss, "aw", @nobits
ra_save:
	.space	4
	.space	4	/* the executables have 8 bytes */

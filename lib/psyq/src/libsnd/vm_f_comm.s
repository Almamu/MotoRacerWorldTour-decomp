/* libsnd VM_F's: commons (PsyQ's XBSS, tentative definitions in Sony's C), which
 * psylink allocated itself, apart from the objects, right after SSINIT's.
 * ld would allocate a common after every object's .bss, so the
 * executables' layout of them is written here, an object linked after
 * VM_F (docs/libraries.md, "Commons"). */

	.bss
	.align	1
	.globl	_svm_okon1
_svm_okon1:
	.space	2
	.align	1
	.globl	_svm_okon2
_svm_okon2:
	.space	2
	.align	1
	.globl	_svm_orev1
_svm_orev1:
	.space	2
	.align	1
	.globl	_svm_orev2
_svm_orev2:
	.space	2
	.align	1
	.globl	_svm_onos1
_svm_onos1:
	.space	2
	.align	1
	.globl	_svm_onos2
_svm_onos2:
	.space	2
	.align	3
	.globl	_svm_voice
_svm_voice:
	.space	0x540
	.align	3
	.globl	_svm_sreg_dirty
_svm_sreg_dirty:
	.space	0x18
	.align	2
	.globl	_autopan
_autopan:
	.space	4
	.align	3
	.globl	_svm_sreg_buf
_svm_sreg_buf:
	.space	0x180
	.align	2
	.globl	_autovol
_autovol:
	.space	4
	.align	2
	.globl	_svm_envx_ptr
_svm_envx_ptr:
	.space	4
	.align	3
	.globl	_svm_envx_hist
_svm_envx_hist:
	.space	0x40
	.align	1
	.globl	_svm_okof1
_svm_okof1:
	.space	2
	.align	1
	.globl	_svm_okof2
_svm_okof2:
	.space	2
	.space	4	/* nothing names it (the release's other commons) */

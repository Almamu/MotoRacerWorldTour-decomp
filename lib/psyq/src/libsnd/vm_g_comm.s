/* libsnd VM_G's (a module of nothing but commons): commons (PsyQ's XBSS, tentative definitions in Sony's C), which
 * psylink allocated itself, apart from the objects, right after VM_F's.
 * ld would allocate a common after every object's .bss, so the
 * executables' layout of them is written here, an object linked after
 * VM_G (docs/libraries.md, "Commons"). */

	.bss
	.align	3
	.globl	_svm_rattr
_svm_rattr:
	.space	0x14
	.align	3
	.globl	_svm_vab_pg
_svm_vab_pg:
	.space	0x40
	.align	3
	.globl	_svm_vab_vh
_svm_vab_vh:
	.space	0x40
	.align	1
	.globl	_svm_damper
_svm_damper:
	.space	2
	.align	3
	.globl	_svm_vab_tn
_svm_vab_tn:
	.space	0x40
	.align	1
	.globl	_svm_stereo_mono
_svm_stereo_mono:
	.space	2
	.align	1
	.globl	kMaxPrograms
kMaxPrograms:
	.space	2
	.align	2
	.globl	_svm_pg
_svm_pg:
	.space	4
	.align	2
	.globl	_svm_vg
_svm_vg:
	.space	4
	.align	2
	.globl	_svm_vh
_svm_vh:
	.space	4
	.align	2
	.globl	_svm_tn
_svm_tn:
	.space	4
	.globl	_SsVmMaxVoice
_SsVmMaxVoice:
	.space	1
	.align	2
	.globl	_svm_vab_not_send_size
_svm_vab_not_send_size:
	.space	4
	.align	3
	.globl	_svm_cur
_svm_cur:
	.space	0x1a
	.align	3
	.globl	_svm_vab_used
_svm_vab_used:
	.space	0x10
	.globl	_svm_auto_kof_mode
_svm_auto_kof_mode:
	.space	1
	.align	3
	.globl	_svm_vab_total
_svm_vab_total:
	.space	0x40
	.align	1
	.globl	_svm_vab_count
_svm_vab_count:
	.space	2
	.align	3
	.globl	_svm_vab_start
_svm_vab_start:
	.space	0x40

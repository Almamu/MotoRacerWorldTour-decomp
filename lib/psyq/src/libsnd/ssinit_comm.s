/* libsnd SSINIT's: commons (PsyQ's XBSS, tentative definitions in Sony's C), which
 * psylink allocated itself, apart from the objects, right after libspu's commons.
 * ld would allocate a common after every object's .bss, so the
 * executables' layout of them is written here, an object linked after
 * SSINIT (docs/libraries.md, "Commons"). */

	.bss
	.align	3
	.globl	SsFCALL
SsFCALL:
	.space	0x94
	.align	2
	.globl	_snd_ev_flag
_snd_ev_flag:
	.space	4
	.align	2
	.globl	_snd_openflag
_snd_openflag:
	.space	4
	.align	2
	.globl	VBLANK_MINUS
VBLANK_MINUS:
	.space	4
	.align	3
	.globl	_ss_score
_ss_score:
	.space	0x80
	.align	3
	.globl	_SsMarkCallback
_SsMarkCallback:
	.space	0x800
	.align	1
	.globl	_snd_seq_s_max
_snd_seq_s_max:
	.space	2
	.align	1
	.globl	_snd_seq_t_max
_snd_seq_t_max:
	.space	2
	.space	12	/* nothing names them (the release's other commons) */

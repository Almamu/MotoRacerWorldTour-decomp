/* libcd's streaming globals (CDROM's and the C_0xx modules'): commons (PsyQ's XBSS, tentative definitions in Sony's C), which
 * psylink allocated itself, apart from the objects, right after CDROM's .bss.
 * ld would allocate a common after every object's .bss, so the
 * executables' layout of them is written here, an object linked after
 * CDROM (docs/libraries.md, "Commons"). */

	.bss
	.align	2
	.globl	Stframe_no
Stframe_no:
	.space	4
	.align	1
	.globl	Stsector_offset
Stsector_offset:
	.space	2
	.align	2
	.globl	StRgb24
StRgb24:
	.space	4
	.align	2
	.globl	StCdIntrFlag
StCdIntrFlag:
	.space	4
	.align	2
	.globl	StCHANNEL
StCHANNEL:
	.space	4
	.align	2
	.globl	StStartFrame
StStartFrame:
	.space	4
	.align	2
	.globl	CChannel
CChannel:
	.space	4
	.align	2
	.globl	StFinalSector
StFinalSector:
	.space	4
	.align	2
	.globl	StEmu_Idx
StEmu_Idx:
	.space	4
	.align	2
	.globl	StRingIdx1
StRingIdx1:
	.space	4
	.align	2
	.globl	StRingIdx2
StRingIdx2:
	.space	4
	.align	2
	.globl	StRingIdx3
StRingIdx3:
	.space	4
	.align	2
	.globl	StEmu_Addr
StEmu_Addr:
	.space	4
	.align	2
	.globl	StEndFrame
StEndFrame:
	.space	4
	.align	2
	.globl	StSTART_FLAG
StSTART_FLAG:
	.space	4
	.align	2
	.globl	StRingBase
StRingBase:
	.space	4
	.align	2
	.globl	StRingAddr
StRingAddr:
	.space	4
	.align	2
	.globl	StRingSize
StRingSize:
	.space	4

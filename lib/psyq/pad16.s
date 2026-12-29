# Appended to the assembly of each module built with Sony's toolchain (the
# Makefile's module rule). Sony built its libraries with binutils 2.8's as
# for ECOFF, which pads every section of an object to a multiple of 16 bytes
# (zeros: nops in .text), and psylink linked the objects as they were,
# unaligned, the padding between them (S_INI's .text, 0x158 bytes of code,
# is 0x160, at 0x800B2EBC). Its as for ELF, which assembles them here,
# doesn't pad: this does what the ECOFF one did. cc1's statics without an
# initializer (.lcomm) are in .bss's subsection 1, after its other contents,
# and padded with them; the commons psylink allocated after the object
# (SDK_XBSS, lib/psyq/include/sdkpad.h) are in subsection 2, after the
# padding.
#
# A module the executables have without some of the release's functions
# keeps the padding the release object's .text had, which rounding its own
# size doesn't give: the Makefile gives the count (PSYQ_TEXT_PAD, as's
# --defsym psyq_text_pad), which is used instead.
	.text
	.ifdef psyq_text_pad
	.if psyq_text_pad
	.space psyq_text_pad
	.endif
	.else
	.align 4
	.endif
	.data
	.align 4
	.rdata
	.align 4
	.bss 1
	.align 4

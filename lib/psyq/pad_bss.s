# Appended to a PsyQ module's assembly (MODULE_PAD_BSS, Makefile): the zeros
# that pad its .bss to Sony's object's size, pad_bss bytes (4, 8 or 12; as
# --defsym). as lays out each .lcomm (cc1's statics without an initializer)
# after the section's other contents, in order, so the padding is .lcomms
# too, the last; words, as one of 8 bytes or more would be aligned to 8.
	.if pad_bss >= 4
	.lcomm $Lpad_bss0, 4
	.endif
	.if pad_bss >= 8
	.lcomm $Lpad_bss1, 4
	.endif
	.if pad_bss >= 12
	.lcomm $Lpad_bss2, 4
	.endif

# Appended to a whole PsyQ module's assembly (MODULE_PAD16, Makefile): Sony's
# objects have each section padded with zeros to a multiple of 16 bytes (nops
# in .text), and the executables have the padding where one module ends and
# the next begins. A section that's a multiple already gets a zero-length
# .space, which as warns about (the module rule passes it -W). pad16_text_skew
# (as --defsym, MODULE_PAD16_SKEW) is where the .text started in Sony's object
# when the executables lack the functions before it.
	.text
	.space (16 - ((. - $Lpad16_text + pad16_text_skew) & 15)) & 15
	.data
	.space (16 - ((. - $Lpad16_data) & 15)) & 15
	.rdata
	.space (16 - ((. - $Lpad16_rdata) & 15)) & 15

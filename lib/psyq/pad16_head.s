# Prepended to a whole PsyQ module's assembly (MODULE_PAD16, Makefile): marks
# where each of its sections starts, for pad16_tail.s.
	.text
$Lpad16_text:
	.data
$Lpad16_data:
	.rdata
$Lpad16_rdata:

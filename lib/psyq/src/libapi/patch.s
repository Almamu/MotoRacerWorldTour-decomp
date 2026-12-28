/* libapi PATCH's .bss: what _patch_pad keeps (a return address, the BIOS's
 * pad routines' addresses). libapi PAD's PAD_init and InitPAD call that
 * function, and the linker that made the executables left out the code
 * nothing calls (all of PATCH's, all of PAD's but ReadInitPadFlag) but kept
 * every module's data: the game has these 16 bytes after CHCLRPAD's .bss.
 *
 * Adapted from psy-q-decomp's src/api/gnu/patch.s
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: only its .bss. */

	.lcomm	store, 4
	.lcomm	ret_adr, 4
	.lcomm	_start_pad, 4
	.lcomm	_stop_pad, 4

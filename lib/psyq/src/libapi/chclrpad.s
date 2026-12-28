/* libapi CHCLRPAD's .bss: the return address _remove_ChgclrPAD keeps. libapi
 * PAD's PAD_init and InitPAD call that function, and the linker that made the
 * executables left out the code nothing calls (all of CHCLRPAD's, all of
 * PAD's but ReadInitPadFlag) but kept every module's data: the game has
 * these 16 bytes after PAD's .bss.
 *
 * Adapted from psy-q-decomp's src/api/gnu/chclrpad.s
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: only its .bss. */

	.lcomm	store, 16

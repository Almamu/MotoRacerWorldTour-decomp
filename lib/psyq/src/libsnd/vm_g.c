/* libsnd VM_G.OBJ: the voice manager's globals, nothing but commons (PsyQ's
 * XBSS), which psylink laid out after VM_F's: vm_g_comm.s. The C declares them in
 * libsnd_i.h. _svm_vg, which nothing uses, is where 4 bytes are left
 * between _svm_pg and _svm_vh.
 *
 * psy-q-decomp has no VM_G: written here from 4.4's VM_G.OBJ (its symbols
 * and their sizes). */



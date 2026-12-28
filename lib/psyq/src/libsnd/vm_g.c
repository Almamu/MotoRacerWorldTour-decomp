/* libsnd VM_G.OBJ: the voice manager's globals, nothing but commons (PsyQ's
 * XBSS), defined here as psylink laid them out, after VM_F's (SDK_XBSS; the
 * boot executable's 0x801CFAB0-0x801CFC70). The C declares them in
 * libsnd_i.h. _svm_vg, which nothing uses, is where 4 bytes are left
 * between _svm_pg and _svm_vh.
 *
 * psy-q-decomp has no VM_G: written here from 4.4's VM_G.OBJ (its symbols
 * and their sizes). */

#include "sdkpad.h"

SDK_XBSS(_svm_rattr, 0x14);
SDK_XBSS(_svm_vab_pg, 0x40);
SDK_XBSS(_svm_vab_vh, 0x40);
SDK_XBSS(_svm_damper, 2);
SDK_XBSS(_svm_vab_tn, 0x40);
SDK_XBSS(_svm_stereo_mono, 2);
SDK_XBSS(kMaxPrograms, 2);
SDK_XBSS(_svm_pg, 4);
SDK_XBSS(_svm_vg, 4);
SDK_XBSS(_svm_vh, 4);
SDK_XBSS(_svm_tn, 4);
SDK_XBSS(_SsVmMaxVoice, 1);
SDK_XBSS(_svm_vab_not_send_size, 4);
SDK_XBSS(_svm_cur, 0x1A);
SDK_XBSS(_svm_vab_used, 0x10);
SDK_XBSS(_svm_auto_kof_mode, 1);
SDK_XBSS(_svm_vab_total, 0x40);
SDK_XBSS(_svm_vab_count, 2);
SDK_XBSS(_svm_vab_start, 0x40);

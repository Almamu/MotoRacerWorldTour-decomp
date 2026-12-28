/* libsnd VM_NOWOF.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/snd/vm_nowof.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libsnd_i.h"

void _SsVmKeyOffNow(int mode) {
    int bitsUpper;
    int bitsLower;
    u16 voice;

    voice = _svm_cur.voice;
    if (voice < 16) {
        bitsLower = 1 << voice;
        bitsUpper = 0;
    } else {
        bitsLower = 0;
        bitsUpper = 1 << (voice - 16);
    }
    _svm_voice[voice].unk1b = 0;
    _svm_voice[voice].unk04 = 0;
    _svm_voice[voice].vag_idx = 0;
#if VERSION == 36
    _svm_okof1 = bitsLower | _svm_okof1;
    _svm_okof2 = bitsUpper | _svm_okof2;
#else
    _svm_okof1 |= bitsLower;
    _svm_okof2 |= bitsUpper;
#endif
    _svm_okon1 &= ~_svm_okof1;
    _svm_okon2 &= ~_svm_okof2;
}

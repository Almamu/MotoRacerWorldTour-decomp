/* libspu S_SNV.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/s_snv.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: what -Wall asks for (casts, declarations). */

#if VERSION <= 30
#include "spu_old.h"

unsigned long SpuSetNoiseVoice(long on_off, unsigned long voice_bit) {
    long v;

    switch (on_off) {
    case 1:
        _spu_ioctl(_spu_fd, 0x52, &voice_bit);
        break;
    case 0:
        _spu_ioctl(_spu_fd, 0x54, &voice_bit);
        break;
    }
    _spu_ioctl(_spu_fd, 0x53, &v);
    return v;
}
#else /* VERSION > 30 */
#include "libspu_i.h"

unsigned long SpuSetNoiseVoice(long on_off, unsigned long voice_bit) {
    return _SpuSetAnyVoice(on_off, voice_bit, 0xCA, 0xCB);
}
#endif /* VERSION > 30 */

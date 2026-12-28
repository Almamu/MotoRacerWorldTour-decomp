/* libspu SR_GAKS.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/sr_gaks.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: _spu_keystat as libspu_40.h
 * declares it; SpuRGetAllKeysStatus static with SR_GAKS_SECOND_ONLY;
 * SpuGetAllKeysStatus (4.3's) tests the key's bit in _spu_keystat first and
 * reads the volume through raw[], its count in a variable. */

#if VERSION <= 30
#define SPU_OLD_LOCAL_RXX
#define SpuRGetAllKeysStatus header_SpuRGetAllKeysStatus
#include "spu_old.h"
#undef SpuRGetAllKeysStatus

long SpuRGetAllKeysStatus(char *status, long min, long max) {
    s32 last_voice;
    s32 var_a1;
    s32 voice;
    s32 var_v0;
    s8 *var_a2;
    u16 volume;
    if (min < 0) {
        min = 0;
    }
    if (min < NUM_SPU_CHANNELS) {
        if (max >= NUM_SPU_CHANNELS) {
            max = NUM_SPU_CHANNELS - 1;
        }
    } else {
        return -3;
    }
    if ((max < 0) || (max < min)) {
        return -3;
    }
    voice = min;
    last_voice = max + 1;

    for (voice = min; voice < last_voice; voice++) {
        volume = _spu_RXX->raw[(8 * voice) + 6];
        if ((1 << voice) & _spu_keystat) {
            if (volume != 0) {
                status[voice] = 1;
            } else {
                status[voice] = 3;
            }
        } else if (volume != 0) {
            status[voice] = 2;
        } else {
            status[voice] = 0;
        }
    }

    return 0;
}
#else
#if VERSION == 40
#include "libspu_i.h"
inline long SpuRGetAllKeysStatus(long min, long max, char *status) {
    s32 voice;
    u16 volume;

    if (min < 0) {
        min = 0;
    }

    if (min >= 24) {
        return -3;
    }

    if (max >= 24) {
        max = 24 - 1;
    }

    if ((max < 0) || (max < min)) {
        return -3;
    }

    max++;

    for (voice = min; voice < max; voice++) {
        volume = _spu_RXX->raw[(8 * voice) + 6];
        if (_spu_keystat & (1 << voice)) {
            if (volume != 0) {
                status[voice] = 1;
            } else {
                status[voice] = 3;
            }
        } else if (volume != 0) {
            status[voice] = 2;
        } else {
            status[voice] = 0;
        }
    }

    return 0;
}

void SpuGetAllKeysStatus(char *status) {
    SpuRGetAllKeysStatus(0, 24, status);
}
#else
#include "libspu_i.h"

#define NUM_SPU_CHANNELS 24

/* The game's build of the module has only SpuGetAllKeysStatus: this one is
 * static there, and not emitted (SR_GAKS_SECOND_ONLY). */
#ifdef SR_GAKS_SECOND_ONLY
static
#endif
    long SpuRGetAllKeysStatus(long min, long max, char *status) {
    s32 last_voice;
    s32 var_a1;
    s32 voice;
    s32 var_v0;
    s8 *var_a2;
    u16 volume;
    if (min < 0) {
        min = 0;
    }
    if (min < NUM_SPU_CHANNELS) {
        if (max >= NUM_SPU_CHANNELS) {
            max = NUM_SPU_CHANNELS - 1;
        }
    } else {
        return -3;
    }
    if ((max < 0) || (max < min)) {
        return -3;
    }
    voice = min;
    last_voice = max + 1;

    for (voice = min; voice < last_voice; voice++) {
        volume = _spu_RXX->raw[(8 * voice) + 6];
        if ((1 << voice) & _spu_keystat) {
            if (volume != 0) {
                status[voice] = 1;
            } else {
                status[voice] = 3;
            }
        } else if (volume != 0) {
            status[voice] = 2;
        } else {
            status[voice] = 0;
        }
    }

    return 0;
}

void SpuGetAllKeysStatus(char *status) {
    s32 voice;
    u16 volumex;
    s32 max;

    max = NUM_SPU_CHANNELS;
    for (voice = 0; voice < max; voice++) {
        volumex = _spu_RXX->raw[(8 * voice) + 6];
        if (_spu_keystat & (1 << voice)) {
            if (volumex != 0) {
                status[voice] = 1;
            } else {
                status[voice] = 3;
            }
        } else if (volumex != 0) {
            status[voice] = 2;
        } else {
            status[voice] = 0;
        }
    }
}
#endif
#endif

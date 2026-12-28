/* libsnd PLAY.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/snd/play.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libsnd_i.h"

#if VERSION <= 33
void Snd_play(s16 arg0, s16 arg1) {
    SeqPlay(arg0, arg1);
}
#else
void _SsSndPlay(s16 arg0, s16 arg1) {
    _SsSeqPlay(arg0, arg1);
}
#endif
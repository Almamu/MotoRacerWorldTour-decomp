/* libspu S_INI.OBJ: _SpuInit and SpuStart, and the globals of libspu's
 * state (the DMA event, the reverb's attributes, the voices' centre notes).
 * The module that includes this sets VERSION (43, 44) for its version stamp.
 *
 * Adapted from psy-q-decomp's src/spu/s_ini.c (VERSION 43)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: only the 4.x path, 4.4's
 * stamp; built with cygnus-2.7.2-pre970318's cc1 and -O3 (Makefile). */

#include "libspu_i.h"

static u8 __ps_libinfo__[] USED = {
#if VERSION == 43
    'P',    's',    '\x11', '\x25', '\x9B',
    '\x53', '\x43', '\x00'
#else
    'P',    's',    '\x11', '\x00', '\x00',
    '\x00', '\x44', '\x00'
#endif
};
s32 _spu_EVdma = 0;
u32 _spu_keystat = 0;
s32 _spu_trans_mode = 0;
long _spu_rev_flag = 0;
s32 _spu_rev_reserve_wa = 0;
s32 _spu_rev_offsetaddr = 0;
SpuReverbAttr _spu_rev_attr = {0u, 0, {0, 0}, 0, 0};
vs32 _spu_RQvoice = 0;
vs32 _spu_RQmask = 0;
u16 _spu_voice_centerNote[24] = {0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
                                 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
                                 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000};
s32 _spu_env = 0;

extern int EnterCriticalSection(void);
extern long OpenEvent(unsigned long, long, long, long (*func)());
extern long EnableEvent(long);
extern void ExitCriticalSection(void);
extern int ResetCallback(void);
extern void _SpuDataCallback(void (*func)(void));

void _SpuInit(s32 arg0) {
    s32 i;

    ResetCallback();
    _spu_init(arg0);

    if (arg0 == 0) {
        for (i = 0; i < 0x18; i++) {
            _spu_voice_centerNote[i] = 0xC000;
        }
    }

    SpuStart();
    _spu_rev_flag = 0;
    _spu_rev_reserve_wa = 0;
    _spu_rev_attr.mode = 0;
    _spu_rev_attr.depth.left = 0;
    _spu_rev_attr.depth.right = 0;
    _spu_rev_attr.delay = 0;
    _spu_rev_attr.feedback = 0;
    _spu_rev_offsetaddr = _spu_rev_startaddr[0];
    _spu_FsetRXX(0xD1, _spu_rev_offsetaddr, 0);
    _spu_AllocBlockNum = 0;
    _spu_AllocLastNum = 0;
    _spu_memList = 0;
    _spu_trans_mode = 0;
    _spu_transMode = 0;
    _spu_keystat = 0;
    _spu_RQmask = 0;
    _spu_RQvoice = 0;
    _spu_env = 0;
}

s32 _spu_isCalled = 0;

void SpuStart(void) {
    if (_spu_isCalled == 0) {
        _spu_isCalled = 1;
        EnterCriticalSection();
        _SpuDataCallback(_spu_FiDMA);
        _spu_EVdma = OpenEvent(0xF0000009U, 0x20, 0x2000, NULL);
        EnableEvent(_spu_EVdma);
        ExitCriticalSection();
    }
}

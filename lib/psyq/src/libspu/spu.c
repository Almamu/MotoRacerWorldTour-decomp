/* libspu SPU.OBJ (libspu's low level: _spu_init, the transfers, the
 * registers). The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/spu.c with the spu_i.c and spu_sb.c it
 * includes (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: only its 4.x form (VERSION
 * 40 on), the two included files in it; _spu_Fr_, _spu_Fr and _spu_FgetRXXa
 * (nothing calls them) left out with SPU_LINKED_ONLY. */

#include "libspu_i.h"
#include "sdkpad.h"
extern int printf(char *fmt, ...);
extern void DeliverEvent(unsigned long, unsigned long);

s32 _spu_init(s32 arg0);
static void _spu_FwriteByIO(void *_arg0, u32 arg1);
void _spu_FiDMA(void);
void _spu_Fr_(s32 arg0, u16 arg1, s32 arg2);
s32 _spu_t(s32 arg0, ...);
u32 _spu_Fw(void *arg0, u32 arg1);
u32 _spu_Fr(u32 arg0, u32 arg1);
void _spu_FsetRXX(u32 offset, u32 value, u32 mode);
u32 _spu_FsetRXXa(s32 arg0, u32 arg1);
s32 _spu_FgetRXXa(s32 arg0, s32 arg1);
void _spu_FsetPCR(s32 arg0);
static void _spu_FsetDelayW(void);
static void _spu_FsetDelayR(void);
void _spu_Fw1ts(void);

union SpuUnion *_spu_RXX = (union SpuUnion *)0x1F801C00;
static volatile int *_spu_madr = (vs32 *)0x1F8010C0;
static volatile int *_spu_bcr = (vs32 *)0x1F8010C4;
static volatile int *_spu_chcr = (vs32 *)0x1F8010C8;
static volatile int *_spu_sys_pcr = (vs32 *)0x1F8010F0;
static volatile int *_spu_delay = (vs32 *)0x1F801014;
u16 _spu_tsa = 0;
s32 _spu_transMode = 0;
s32 _spu_addrMode = 0;
s32 _spu_mem_mode = 2;
s32 _spu_mem_mode_plus = 3;
s32 _spu_mem_mode_unit = 8;
s32 _spu_mem_mode_unitM = 7;
s32 _spu_inTransfer = 1;
volatile SpuIRQCallbackProc _spu_transferCallback = NULL;
volatile SpuTransferCallbackProc _spu_IRQCallback = NULL;

/* _spu_RQ is a common (PsyQ's XBSS), which psylink allocated with libspu's
 * other one, SpuCommonError (S_SCMV's, S_SCCV's, S_SCCM's, S_SCA's: nothing
 * uses it, so no code says where it is), after libpad WAITRC2's and before
 * libsnd's: both are defined here, where the executables have them. */
extern volatile u16 _spu_RQ[10];
SDK_XBSS(_spu_RQ, 20);
SDK_XBSS(SpuCommonError, 4);

s32 _spu_init(s32 arg0) {
    u32 wait_count;
    int i;
    static u8 _spu_dummy[16] = {7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7};

    *_spu_sys_pcr |= 0xB0000;
    _spu_RXX->rxx.main_vol.left = 0;
    _spu_RXX->rxx.main_vol.right = 0;
    _spu_RXX->rxx.spucnt = 0;
    _spu_transMode = 0;
    _spu_addrMode = 0;
    _spu_tsa = 0;
    _spu_Fw1ts();
    _spu_RXX->rxx.main_vol.left = 0;
    _spu_RXX->rxx.main_vol.right = 0;

    for (wait_count = 0; _spu_RXX->rxx.spustat & 0x7FF; wait_count++) {
        if (wait_count + 1 > 0xF00) {
            printf("SPU:T/O [%s]\n", "wait (reset)");
            break;
        }
    }

    _spu_mem_mode = 2;
    _spu_mem_mode_plus = 3;
    _spu_mem_mode_unit = 8;
    _spu_mem_mode_unitM = 7;
    _spu_RXX->rxx.data_trans = 4;
    _spu_RXX->rxx.rev_vol.left = 0;
    _spu_RXX->rxx.rev_vol.right = 0;
    _spu_RXX->rxx.key_off[0] = 0xFFFF;
    _spu_RXX->rxx.key_off[1] = 0xFFFF;
    _spu_RXX->rxx.rev_mode[0] = 0;
    _spu_RXX->rxx.rev_mode[1] = 0;

    for (i = 0; i < 10; i++) {
        _spu_RQ[i] = 0;
    }

    if (arg0 == 0) {
        _spu_RXX->rxx.chan_fm[0] = 0;
        _spu_RXX->rxx.chan_fm[1] = 0;
        _spu_RXX->rxx.noise_mode[0] = 0;
        _spu_RXX->rxx.noise_mode[1] = 0;
        _spu_RXX->rxx.cd_vol.left = 0;
        _spu_RXX->rxx.cd_vol.right = 0;
        _spu_RXX->rxx.ex_vol.left = 0;
        _spu_RXX->rxx.ex_vol.right = 0;
        _spu_tsa = 0x200;

        _spu_FwriteByIO(&_spu_dummy, ARRAY_COUNT(_spu_dummy));

        for (i = 0; i < 24; i++) {
            _spu_RXX->rxx.voice[i].volume.left = 0;
            _spu_RXX->rxx.voice[i].volume.right = 0;
            _spu_RXX->rxx.voice[i].pitch = 0x3fff;
            _spu_RXX->rxx.voice[i].addr = 0x200;
            _spu_RXX->rxx.voice[i].adsr[0] = 0;
            _spu_RXX->rxx.voice[i].adsr[1] = 0;
        }

        _spu_RXX->rxx.key_on[0] = 0xFFFF;
        _spu_RXX->rxx.key_on[1] = 0xFF;
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_RXX->rxx.key_off[0] = 0xFFFF;
        _spu_RXX->rxx.key_off[1] = 0xFF;
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
    }

    _spu_inTransfer = 1;
    _spu_RXX->rxx.spucnt = 0xC000;
    _spu_transferCallback = NULL;
    _spu_IRQCallback = NULL;
    return 0;
}

static void _spu_FwriteByIO(void *_arg0, u32 arg1) {
    u16 temp_a1_2;
    s32 var_v1;
    s32 var_s0;
    u16 cnt;
    u16 *arg0 = _arg0;

    temp_a1_2 = _spu_RXX->rxx.spustat & 0x7FF;
    _spu_RXX->rxx.trans_addr = _spu_tsa;
    _spu_Fw1ts();

    for (; arg1; arg1 -= var_s0) {
        if (arg1 <= 0x40) {
            var_s0 = arg1;
        } else {
            var_s0 = 0x40;
        }

        for (var_v1 = 0; var_v1 < var_s0; var_v1 += 2) {
            _spu_RXX->rxx.trans_fifo = *arg0++;
        }

        cnt = _spu_RXX->rxx.spucnt;
        cnt &= ~0x30;
        cnt |= 0x10;
        _spu_RXX->rxx.spucnt = cnt;
        _spu_Fw1ts();

        for (var_v1 = 0; _spu_RXX->rxx.spustat & 0x400;) {
            if ((u32)++var_v1 > 0xF00U) {
                printf("SPU:T/O [%s]\n", "wait (wrdy H -> L)");
                break;
            }
        }

        _spu_Fw1ts();
        _spu_Fw1ts();
    }

    cnt = _spu_RXX->rxx.spucnt;
    cnt &= ~0x30;
    cnt |= 0x0;
    _spu_RXX->rxx.spucnt = cnt;

    for (var_v1 = 0; (_spu_RXX->rxx.spustat & 0x7FF) != temp_a1_2;) {
        if ((u32)++var_v1 > 0xF00U) {
            printf("SPU:T/O [%s]\n", "wait (dmaf clear/W)");
            break;
        }
    }
}

static int _spu_dma_mode = 0;
static s32 _spu_transfer_startaddr = 0;
static s32 _spu_transfer_time = 0;

void _spu_FiDMA(void) {
    s32 i;

    if (_spu_dma_mode == 0) {
        _spu_Fw1ts();
    }

    _spu_RXX->rxx.spucnt &= ~0x30;

    for (i = 0; _spu_RXX->rxx.spucnt & 0x30;) {
        if ((u32)++i > 0xF00U) {
            break;
        }
    }

    if (_spu_transferCallback) {
        _spu_transferCallback();
    } else {
        DeliverEvent(0xF0000009, 0x20);
    }
}

#ifndef SPU_LINKED_ONLY
void _spu_Fr_(s32 arg0, u16 arg1, s32 arg2) {
    _spu_RXX->rxx.trans_addr = arg1;
    _spu_Fw1ts();
    _spu_RXX->rxx.spucnt |= 0x30;
    _spu_Fw1ts();
    _spu_FsetDelayR();
    *_spu_madr = arg0;
    *_spu_bcr = (arg2 << 0x10) | 0x10;
    _spu_dma_mode = 1;
    *_spu_chcr = 0x01000200;
}
#endif

s32 _spu_t(s32 arg0, ...) {
    u16 var_a0;
    s32 var_a2;
    u32 var_v1_3;
    va_list args;
    u32 count;
    u16 cnt;

    va_start(args, arg0);

    switch (arg0) {
    case 2:
        count = va_arg(args, u32);
        _spu_RXX->rxx.trans_addr = _spu_tsa = count >> _spu_mem_mode_plus;
        break;
    case 1:
        _spu_dma_mode = 0;

        for (var_v1_3 = 0; _spu_RXX->rxx.trans_addr != _spu_tsa;) {
            if (++var_v1_3 > 0xF00U) {
                return -2;
            }
        }

        cnt = _spu_RXX->rxx.spucnt;
        cnt &= ~0x30;
        cnt |= 0x20;
        _spu_RXX->rxx.spucnt = cnt;
        break;
    case 0:
        _spu_dma_mode = 1;

        for (var_v1_3 = 0; _spu_RXX->rxx.trans_addr != _spu_tsa;) {
            if (++var_v1_3 > 0xF00U) {
                return -2;
            }
        }

        cnt = _spu_RXX->rxx.spucnt;
        cnt &= ~0x30;
        cnt |= 0x30;
        _spu_RXX->rxx.spucnt = cnt;
        break;
    case 3:
        if (_spu_dma_mode == 1) {
            var_a0 = 0x30;
        } else {
            var_a0 = 0x20;
        }

        for (var_v1_3 = 0; (_spu_RXX->rxx.spucnt & 0x30) != var_a0;) {
            if (++var_v1_3 > 0xF00U) {
                return -2;
            }
        }

        if (_spu_dma_mode == 1) {
            _spu_FsetDelayR();
        } else {
            _spu_FsetDelayW();
        }

        count = va_arg(args, u32);
        _spu_transfer_startaddr = count;
        count = va_arg(args, u32);
        _spu_transfer_time = (count / 64);
        _spu_transfer_time += ((count % 64) ? 1 : 0);
        *_spu_madr = _spu_transfer_startaddr;
        *_spu_bcr = (_spu_transfer_time << 0x10) | 0x10;
        if (_spu_dma_mode == 1) {
            var_a2 = 0x01000200;
        } else {
            var_a2 = 0x01000201;
        }
        *_spu_chcr = var_a2;
        break;
    }

    return 0;
}

u32 _spu_Fw(void *arg0, u32 arg1) {
    if (_spu_transMode == 0) {
        _spu_t(2, _spu_tsa << _spu_mem_mode_plus);
        _spu_t(1);
        _spu_t(3, arg0, arg1);
    } else {
        _spu_FwriteByIO(arg0, arg1);
    }

    return arg1;
}

#ifndef SPU_LINKED_ONLY
u32 _spu_Fr(u32 arg0, u32 arg1) {
    _spu_t(2, _spu_tsa << _spu_mem_mode_plus);
    _spu_t(0);
    _spu_t(3, arg0, arg1);
    return arg1;
}
#endif

void _spu_FsetRXX(u32 offset, u32 value, u32 mode) {
    if (mode == 0) {
        _spu_RXX->raw[offset] = value;
    } else {
        _spu_RXX->raw[offset] = value >> _spu_mem_mode_plus;
    }
}

u32 _spu_FsetRXXa(s32 arg0, u32 arg1) {
#if VERSION >= 41
    u16 temp_a3;
#else
    u32 temp_a3;
#endif

    if ((_spu_mem_mode != 0) && ((arg1 % _spu_mem_mode_unit) != 0)) {
        arg1 += _spu_mem_mode_unit;
        arg1 &= ~_spu_mem_mode_unitM;
    }

    temp_a3 = arg1 >> _spu_mem_mode_plus;
    switch (arg0) {
    case -1:
        return temp_a3 & 0xFFFF;
    case -2:
        return arg1;
    default:
        _spu_RXX->raw[arg0] = temp_a3;
    }

    return arg1;
}

#ifndef SPU_LINKED_ONLY
s32 _spu_FgetRXXa(s32 arg0, s32 arg1) {
    u16 temp_a0;

    temp_a0 = _spu_RXX->raw[arg0];
    switch (arg1) {
    case -1:
        return temp_a0;
    default:
        return temp_a0 << _spu_mem_mode_plus;
    }
}
#endif

void _spu_FsetPCR(s32 arg0) {

    *_spu_sys_pcr &= ~0x70000;
    if (arg0 != 0) {
        *_spu_sys_pcr |= 0x30000;
    } else {
        *_spu_sys_pcr |= 0x50000;
    }
}

static void _spu_FsetDelayW(void) {
    *_spu_delay = (*_spu_delay & 0xF0FFFFFF) | 0x20000000;
}

static void _spu_FsetDelayR(void) {
    *_spu_delay = (*_spu_delay & 0xF0FFFFFF) | 0x22000000;
}

void _spu_Fw1ts(void) {
    volatile s32 counter;
    volatile s32 value;

    value = 13;
    counter = 0;

    while (counter < 60) {
        value = value * 13;
        counter++;
    }
}

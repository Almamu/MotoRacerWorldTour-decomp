/* libspu's internal declarations: its types, the SPU's registers and the globals the libspu modules (lib/psyq/src/libspu/) share.
 *
 * Adapted from psy-q-decomp's src/spu/libspu_40.h
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: an include guard; its part
 * that is libspu's interface (as Sony's LIBSPU.H) in libspu.h. */

#ifndef LIBSPU_40_H
#define LIBSPU_40_H

typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef unsigned short ushort;
typedef unsigned int uint;
typedef unsigned long ulong;
typedef struct _physadr {
    int r[1];
} *physadr;
typedef struct label_t {
    int val[12];
} label_t;
typedef struct _quad {
    long val[2];
} quad;
typedef long daddr_t;
typedef char *caddr_t;
typedef long *qaddr_t;
typedef u_long ino_t;
typedef long swblk_t;
typedef unsigned int size_t;
typedef long time_t;
typedef short dev_t;
typedef long off_t;
typedef u_short uid_t;
typedef u_short gid_t;
#define NBBY 8
#define NULL 0
typedef signed char byte;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef signed long long s64;

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

typedef volatile s8 vs8;
typedef volatile s16 vs16;
typedef volatile s32 vs32;
typedef volatile s64 vs64;

typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;
typedef volatile u64 vu64;

#define USED __attribute__((unused))

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define ABS_ALT(x) ((x) >= 0 ? (x) : -(x))

#define __va_rounded_size(TYPE) (((sizeof(TYPE) + sizeof(int) - 1) / sizeof(int)) * sizeof(int))

#define va_start(AP, LASTARG) (AP = ((char *)&(LASTARG) + __va_rounded_size(LASTARG)))

#define va_end(AP) AP = (char *)NULL

#define va_arg(AP, TYPE) \
    (AP = ((char *)(AP)) += __va_rounded_size(TYPE), \
     *((TYPE *)((char *)(AP) - __va_rounded_size(TYPE))))

typedef char *va_list;

#define ARRAY_COUNT(x) (sizeof(x) / sizeof(x[0]))

#include "libspu.h"

typedef struct tagSpuVoiceRegister {
    SpuVolume volume;
    u16 pitch;
    u16 addr;
    u16 adsr[2];
    u16 volumex;
    u16 loop_addr;
} SPU_VOICE_REG;

typedef struct tagSpuControl {
    SPU_VOICE_REG voice[24];
    SpuVolume main_vol;
    SpuVolume rev_vol;

    u16 key_on[2];
    u16 key_off[2];
    u16 chan_fm[2];
    u16 noise_mode[2];
    u16 rev_mode[2];
    u32 chan_on;
    u16 unk;
    u16 rev_work_addr;
    u16 irq_addr;
    u16 trans_addr;
    u16 trans_fifo;
    u16 spucnt;
    u16 data_trans;
    u16 spustat;
    SpuVolume cd_vol;
    SpuVolume ex_vol;
    SpuVolume main_volx;
    SpuVolume unk_vol;

    u16 dAPF1;
    u16 dAPF2;
    u16 vIIR;
    u16 vCOMB1;
    u16 vCOMB2;
    u16 vCOMB3;
    u16 vCOMB4;
    u16 vWALL;
    u16 vAPF1;
    u16 vAPF2;
    u16 mLSAME;
    u16 mRSAME;
    u16 mLCOMB1;
    u16 mRCOMB1;
    u16 mLCOMB2;
    u16 mRCOMB2;
    u16 dLSAME;
    u16 dRSAME;
    u16 mLDIFF;
    u16 mRDIFF;
    u16 mLCOMB3;
    u16 mRCOMB3;
    u16 mLCOMB4;
    u16 mRCOMB4;
    u16 dLDIFF;
    u16 dRDIFF;
    u16 mLAPF1;
    u16 mRAPF1;
    u16 mLAPF2;
    u16 mRAPF2;
    u16 vLIN;
    u16 vRIN;
} SPU_RXX;

union SpuUnion {
    SPU_RXX _rxx;
    SPU_RXX rxxnv;
    volatile SPU_RXX rxx;
    u16 _raw[0x100];
    volatile u16 raw[0x100];
};

typedef struct {

    u16 m_dAPF1;
    u16 m_dAPF2;

    s16 m_vIIR;
    s16 m_vCOMB1;
    s16 m_vCOMB2;
    s16 m_vCOMB3;
    s16 m_vCOMB4;
    s16 m_vWALL;
    s16 m_vAPF1;
    s16 m_vAPF2;

    u16 m_mLSAME;
    u16 m_mRSAME;

    u16 m_mLCOMB1;
    u16 m_mRCOMB1;
    u16 m_mLCOMB2;
    u16 m_mRCOMB2;

    u16 m_dLSAME;
    u16 m_dRSAME;

    u16 m_mLDIFF;
    u16 m_mRDIFF;

    u16 m_mLCOMB3;
    u16 m_mRCOMB3;
    u16 m_mLCOMB4;
    u16 m_mRCOMB4;

    u16 m_dLDIFF;
    u16 m_dRDIFF;

    u16 m_mLAPF1;
    u16 m_mRAPF1;
    u16 m_mLAPF2;
    u16 m_mRAPF2;

    s16 m_vLIN;
    s16 m_vRIN;
} ReverbRegisters;

#define SPU_REV_MASK_dAPF1 (1U << 0)
#define SPU_REV_MASK_dAPF2 (1U << 1)
#define SPU_REV_MASK_vIIR (1U << 2)
#define SPU_REV_MASK_vCOMB1 (1U << 3)
#define SPU_REV_MASK_vCOMB2 (1U << 4)
#define SPU_REV_MASK_vCOMB3 (1U << 5)
#define SPU_REV_MASK_vCOMB4 (1U << 6)
#define SPU_REV_MASK_vWALL (1U << 7)
#define SPU_REV_MASK_vAPF1 (1U << 8)
#define SPU_REV_MASK_vAPF2 (1U << 9)
#define SPU_REV_MASK_mLSAME (1U << 10)
#define SPU_REV_MASK_mRSAME (1U << 11)
#define SPU_REV_MASK_mLCOMB1 (1U << 12)
#define SPU_REV_MASK_mRCOMB1 (1U << 13)
#define SPU_REV_MASK_mLCOMB2 (1U << 14)
#define SPU_REV_MASK_mRCOMB2 (1U << 15)
#define SPU_REV_MASK_dLSAME (1U << 16)
#define SPU_REV_MASK_dRSAME (1U << 17)
#define SPU_REV_MASK_mLDIFF (1U << 18)
#define SPU_REV_MASK_mRDIFF (1U << 19)
#define SPU_REV_MASK_mLCOMB3 (1U << 20)
#define SPU_REV_MASK_mRCOMB3 (1U << 21)
#define SPU_REV_MASK_mLCOMB4 (1U << 22)
#define SPU_REV_MASK_mRCOMB4 (1U << 23)
#define SPU_REV_MASK_dLDIFF (1U << 24)
#define SPU_REV_MASK_dRDIFF (1U << 25)
#define SPU_REV_MASK_mLAPF1 (1U << 26)
#define SPU_REV_MASK_mRAPF1 (1U << 27)
#define SPU_REV_MASK_mLAPF2 (1U << 28)
#define SPU_REV_MASK_mRAPF2 (1U << 29)
#define SPU_REV_MASK_vLIN (1U << 30)
#define SPU_REV_MASK_vRIN (1U << 31)

typedef struct {
    u32 m_Mask;
    ReverbRegisters m_Regs;
} ReverbPreset;

#define SPU_CONTROL_FLAG_CD_AUDIO_ENABLE (1u << 0)
#define SPU_CONTROL_FLAG_EXT_AUDIO_ENABLE (1u << 1)
#define SPU_CONTROL_FLAG_CD_AUDIO_REVERB (1u << 2)
#define SPU_CONTROL_FLAG_EXT_AUDIO_REVERB (1u << 3)
#define SPU_CONTROL_SRAM_TRANSFER_MODE (1u << 4)
#define SPU_CONTROL_FLAG_IRQ9_ENABLE (1u << 6)
#define SPU_CONTROL_FLAG_MASTER_REVERB (1u << 7)
#define SPU_CONTROL_NOISE_FREQUENCY_STEP (1u << 8)
#define SPU_CONTROL_NOISE_FREQUENCY_SHIFT (1u << 10)
#define SPU_CONTROL_FLAG_MUTE_SPU (1u << 14)
#define SPU_CONTROL_FLAG_SPU_ENABLE (1u << 15)

extern s32 _spu_EVdma;
extern u32 _spu_keystat;
extern s32 _spu_trans_mode;
extern long _spu_rev_flag;
extern s32 _spu_rev_reserve_wa;
extern s32 _spu_rev_offsetaddr;
extern SpuReverbAttr _spu_rev_attr;
extern s32 _spu_RQvoice;
extern vs32 _spu_RQmask;
extern u16 _spu_voice_centerNote[24];
extern s8 _spu_zerobuf[1024];
extern s32 _spu_env;
extern s32 _spu_isCalled;

extern s32 _spu_AllocBlockNum;
extern s32 _spu_AllocLastNum;
extern s8 *_spu_memList;

typedef struct tagSpuMalloc {
    u_long addr;
    u_long size;
} SPU_MALLOC;

#define SPU_MALLOC_RESERVED_FLAG (1 << 28)
#define SPU_MALLOC_DEAD_ENTRY (1 << 29)
#define SPU_MALLOC_END_MARKER (1 << 30)
#define SPU_MALLOC_FREE_ENTRY (1 << 31)
#define SPU_MALLOC_FLAGS \
    (SPU_MALLOC_RESERVED_FLAG | SPU_MALLOC_DEAD_ENTRY | SPU_MALLOC_END_MARKER | \
     SPU_MALLOC_FREE_ENTRY)
#define SPU_MALLOC_ADDR_MASK (~SPU_MALLOC_FLAGS)
#define SPU_MALLOC_DEAD_MARKER (SPU_MALLOC_DEAD_ENTRY | 0x0FFFFFFF)
#define BLK(_i) (&((SPU_MALLOC *)_spu_memList)[_i])
#define AS_BLK(_blk) (((SPU_MALLOC *)(_blk)))
#define _IS_FREE(_blk) (_TAG(_blk) & SPU_MALLOC_FREE_ENTRY)
#define _IS_END(_blk) (_TAG(_blk) & SPU_MALLOC_END_MARKER)
#define _IS_DEAD(_blk) (_TAG(_blk) & SPU_MALLOC_DEAD_ENTRY)
#define _IS_DEAD_MARK(_blk) (_TAG(_blk) == SPU_MALLOC_DEAD_MARKER)
#define BLK_IS_FREE(_i) (_IS_FREE(BLK(_i)))
#define BLK_IS_END(_i) (_IS_END(BLK(_i)))
#define BLK_IS_DEAD(_i) (_IS_DEAD(BLK(_i)))
#define BLK_IS_DEAD_MARK(_i) (_IS_DEAD_MARK(BLK(_i)))
#define _TAG(_blk) (AS_BLK(_blk)->addr)
#define BLK_TAG(_i) (_TAG(_blk))
#define _SIZE(_blk) (AS_BLK(_blk)->size)
#define BLK_SIZE(_i) (_SIZE(BLK(_i)))
#define _ADDR(_blk) (AS_BLK(_blk)->addr & SPU_MALLOC_ADDR_MASK)
#define BLK_ADDR(_i) (_ADDR(BLK(_i)))
#define _ADDR_END(_blk) (_ADDR(_blk) + _SIZE(_blk))
#define BLK_ADDR_END(_i) (_ADDR_END(BLK(_i)))
#define BLK_SWAP(_dst, _src) \
    { \
        u_long _addr, _size; \
\
        _addr = (_src)->addr; \
        _size = (_src)->size; \
\
        (_src)->addr = (_dst)->addr; \
        (_src)->size = (_dst)->size; \
\
        (_dst)->addr = _addr; \
        (_dst)->size = _size; \
    }
#define BLK_SWAP2(_dst, _src, _sz) \
    { \
        u_long _addr, _size; \
\
        _addr = (_src)->addr; \
        _size = (_src)->size; \
\
        (_src)->addr = ((_dst)->addr + _sz) | 0x80000000; \
        (_src)->size = (_dst)->size - _sz; \
\
        (_dst)->addr = _addr; \
        (_dst)->size = _size; \
    }

extern s32 _spu_rev_startaddr[0xA];
extern s32 _spu_rev_workareasize[0xA];
extern ReverbPreset _spu_rev_param[0xA];

extern s32 _spu_init(s32 arg0);
extern void _spu_FiDMA(void);
extern void _spu_Fr_(s32 arg0, u16 arg1, s32 arg2);
extern s32 _spu_t(s32 arg0, ...);
extern u32 _spu_Fw(void *arg0, u32 arg1);
extern u32 _spu_Fr(u32 arg0, u32 arg1);
extern void _spu_FsetRXX(u32 offset, u32 value, u32 mode);
extern u32 _spu_FsetRXXa(s32 arg0, u32 arg1);
extern s32 _spu_FgetRXXa(s32 arg0, s32 arg1);
extern void _spu_FsetPCR(s32 arg0);
extern void _spu_Fw1ts(void);

#if VERSION >= 40
/* Defined in s_sav.c, s_m_util.c, s_sra.c, s_m_int.c, s_dcb.c, s_n2p.c and libapi. */
extern u32 _SpuSetAnyVoice(long on_off, unsigned long voice_bit, s32 arg2, s32 arg3);
extern s32 _SpuIsInAllocateArea_(s32 arg0);
extern void _spu_setReverbAttr(ReverbPreset *preset);
extern void _spu_gcSPU(void);
extern void _SpuDataCallback(void (*func)());
#if VERSION >= 43
extern u16 _spu_note2pitch(int cen_note, int cen_fine, int note, int fine);
#else
extern u16 _spu_note2pitch(u16 arg0, u16 arg1, u16 arg2, u16 arg3);
#endif
extern void *DMACallback(int dma, void (*func)());
extern void WaitEvent(s32);
extern int EnterCriticalSection(void);
extern void ExitCriticalSection(void);
#endif

extern union SpuUnion *_spu_RXX;
extern u16 _spu_tsa;
extern s32 _spu_transMode;
extern s32 _spu_addrMode;
extern s32 _spu_mem_mode;
extern s32 _spu_mem_mode_plus;
extern s32 _spu_mem_mode_unit;
extern s32 _spu_mem_mode_unitM;
extern s32 _spu_inTransfer;
extern volatile SpuIRQCallbackProc _spu_transferCallback;
extern volatile SpuTransferCallbackProc _spu_IRQCallback;

extern vu16 _spu_RQ[10];

#if VERSION >= 40
static void _memcpy(void *_dst, void *_src, u32 _size) {
    char *pDst = (char *)_dst;
    char *pSrc = (char *)_src;

    while (_size--) {
        *pDst++ = *pSrc++;
    }
}
#endif

#if VERSION == 36
#define CALC_VOL(_dst, _val) \
    { \
        u32 x = 0x8000; \
        u32 y = _val; \
\
        if (y < 0x4000) { \
            _dst = _val; \
        } else { \
            _dst = y - x; \
        } \
    }
#else
#define CALC_VOL(_dst, _val) \
    { \
        u32 x = 0x8000; \
        u32 y = _val; \
\
        if (y >= 0x4000) { \
            _dst = y - x; \
        } else { \
            _dst = _val; \
        } \
    }
#endif

extern int printf(char *fmt, ...);

#define NUM_SPU_CHANNELS 24

typedef enum { false, true } bool;

#define SPU_RXX_REV_WA_START_ADDR 0xD1

struct rev_param_entry {
    u32 flags;
    u16 dAPF1;
    u16 dAPF2;
    u16 vIIR;
    u16 vCOMB1;
    u16 vCOMB2;
    u16 vCOMB3;
    u16 vCOMB4;
    u16 vWALL;
    u16 vAPF1;
    u16 vAPF2;
    u16 mLSAME;
    u16 mRSAME;
    u16 mLCOMB1;
    u16 mRCOMB1;
    u16 mLCOMB2;
    u16 mRCOMB2;
    u16 dLSAME;
    u16 dRSAME;
    u16 mLDIFF;
    u16 mRDIFF;
    u16 mLCOMB3;
    u16 mRCOMB3;
    u16 mLCOMB4;
    u16 mRCOMB4;
    u16 dLDIFF;
    u16 dRDIFF;
    u16 mLAPF1;
    u16 mRAPF1;
    u16 mLAPF2;
    u16 mRAPF2;
    u16 vLIN;
    u16 vRIN;
};

#endif /* LIBSPU_40_H */

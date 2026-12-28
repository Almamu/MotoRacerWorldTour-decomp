/* libgpu SYS.OBJ: the GPU's environments (ResetGraph, PutDrawEnv,
 * PutDispEnv, ...), its transfers (LoadImage, StoreImage, MoveImage,
 * ClearImage), the ordering tables (ClearOTagR, DrawOTag) and the command
 * queue under them (_addque2, _exeque, ...), reached through a table of
 * functions (jtb); with the module's data.
 *
 * Adapted from psy-q-decomp's src/gpu/sys.c (VERSION 40)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes, to 4.3's and 4.4's objects
 * (VERSION 43 and 44, which the module that includes this sets): the old GPU's
 * commands only (get_mode, get_cs, get_ce, get_ofs: no new-GPU branch);
 * _version's three types (and def_width, def_height three long);
 * ResetGraph's mode 5; no SetGraphReverse or GetGraphType; ClearOTag and
 * ClearOTagR through a terminator (term); PutDispEnv's display mode first,
 * then the display area from the horizontal ranges per width (hrange,
 * hstep) and video mode; SetDrawEnv without the 64-pixel case and
 * SetDrawEnv2 with it; SetDrawStp, LoadImage2, StoreImage2, MoveImage2,
 * DrawOTag2 and their DMA callback (4.4's _GPU_ResetCallback) added; no
 * _qlog; get_alarm's one message; SetTexWindow, SetPriority, SetDrawStp and
 * SetDrawMode in 4.3's only; the types written out here (psyq.h's
 * declarations of these functions are the game's). Built with
 * cygnus-2.7.2-pre970318's cc1 (Makefile): 970404's allocates the registers
 * of SetGraphQueue, DrawOTag, _otc, _dws and _drs otherwise.
 *
 * The executables lack some of the functions (nothing calls them, and the
 * linker left them out): the module that includes this #defines
 * NO_<function> for each, which makes it static inline, so cc1 leaves it out
 * (its strings stay, as the executables have them). */

#include "sdkpad.h"

/* The parts of the module the including file builds (SYS_PARTS, both by
 * default, with PutDispEnv's C between them): an executable whose copy has
 * PutDispEnv in asm builds the two around it as objects of their own
 * (SYS_SPLIT), with what one part uses of the other's global, under the
 * executable's names (the including file's #defines). */
#define SYS_A 1 /* ResetGraph to PutDispEnv's tables (hrange, hstep) */
#define SYS_B 2 /* from GetDispEnv on, with the module's padding and .bss */
#ifndef SYS_PARTS
#define SYS_PARTS (SYS_A | SYS_B)
#endif
#ifdef SYS_SPLIT
#define SYS_STATIC
#else
#define SYS_STATIC static
#endif

#define NULL 0

typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned long u_long;

typedef struct {
    short x, y;
    short w, h;
} RECT;

typedef struct {
    RECT disp;
    RECT screen;
    u_char isinter, isrgb24, pad0, pad1;
} DISPENV;

typedef struct {
    RECT clip;
    short ofs[2];
    RECT tw;
    u_short tpage;
    u_char dtd, dfe, isbg, r0, g0, b0;
    u_long dr_env[16];
} DRAWENV;

int printf(const char *fmt, ...);

#define LOW(x) (*(int *)&(x))

typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
    u_char r0, g0, b0, code;
} P_TAG;

typedef struct {
    u_long tag;
    u_long code[15];
} DR_ENV;

typedef struct {
    u_long tag;
    u_long code[2];
} DR_TWIN, DR_AREA, DR_OFFSET, DR_PRIO, DR_STP, DR_MODE;

typedef u_long OT_TYPE;

#define setlen(p, _len) (((P_TAG *)(p))->len = (u_char)(_len))
#define setaddr(p, _addr) (((P_TAG *)(p))->addr = (u_long)(_addr))
#define getlen(p) (u_char)(((P_TAG *)(p))->len)
#define termPrim(p) setaddr(p, 0xffffffff)

typedef struct {
    const char *rcsid;
    void (*addque)(void (*)(), u_long *, int);
    int (*addque2)(void (*)(), void *, int, int);
    int (*clr)(RECT *, u_long);
    void (*ctl)(u_long);
    int (*cwb)(u_long *, int);
    void (*cwc)(u_long *);
    int (*drs)(RECT *, u_long *);
    int (*dws)(RECT *, u_long *);
    int (*exeque)(void);
    int (*getctl)(int);
    int (*otc)(u_long *, int);
    int (*param)(int);
    int (*reset)(int);
    u_long (*status)(void);
    int (*sync)(int);
} gpu;

typedef struct {
    u_char version;
    u_char queue_mode;
    u_char level;
    u_char reverse;
    short w;
    short h;
    volatile int cb_pending;
    void (*drawsync_cb)();
    DRAWENV draw;
    DISPENV disp;
} GpuCtl;

typedef struct {
    void (*func)();
    void *param;
    int arg;
    u_long buf[0x15];
} QueueItem;

typedef struct {
    void (*func)();
    void *param;
    int arg;
    int unk;
} QueueLog;

SYS_STATIC void _addque(void (*func)(), u_long *param, int arg);
SYS_STATIC int _addque2(void (*func)(), void *param, int len, int arg);
SYS_STATIC int _clr(RECT *rect, u_long color);
SYS_STATIC void _ctl(u_long cmd);
SYS_STATIC int _cwb(u_long *p, int n);
SYS_STATIC void _cwc(u_long *p);
SYS_STATIC int _drs(RECT *rect, u_long *p);
SYS_STATIC int _dws(RECT *rect, u_long *p);
SYS_STATIC int _exeque(void);
SYS_STATIC int _getctl(int n);
SYS_STATIC int _otc(u_long *ot, int n);
SYS_STATIC int _param(int n);
SYS_STATIC int _reset(int mode);
SYS_STATIC u_long _status(void);
SYS_STATIC int _sync(int mode);
SYS_STATIC void checkRECT(const char *log, RECT *r);
SYS_STATIC void SetDrawEnv2(DR_ENV *dr_env, DRAWENV *env);
static u_long get_mode(int dfe, int dtd, int tpage);
static u_long get_cs(short x, short y);
static u_long get_ce(short x, short y);
static u_long get_ofs(short x, short y);
static u_long get_tw(RECT *tw);
static void set_alarm(void);
static int get_alarm(void);
static int _version(int mode);
SYS_STATIC void memset(void *ptr, int value, int num);
#if VERSION == 43
static void dma_callback(void);
#else
#define dma_callback _GPU_ResetCallback
void dma_callback(void);
#endif

void *memcpy(void *, const void *, int);
void GPU_cw(u_long);
void ResetCallback(void);
int GetVideoMode(void);
int DMACallback(int, void (*)());
int SetIntrMask(int);
int VSync(int);
void SetDrawEnv(DR_ENV *dr_env, DRAWENV *env);
#ifdef SYS_SPLIT
extern gpu *jtbp;
extern u_long com[5];
extern int (*GPU_printf)(const char *fmt, ...);
extern GpuCtl GEnv;
/* The strings part B shares with part A's (cc1 writes a string once). */
extern const char SYS_STR_StoreImage[], SYS_STR_MoveImage[], SYS_STR_DrawOTag[];
#else
#define SYS_STR_StoreImage "StoreImage"
#define SYS_STR_MoveImage "MoveImage"
#define SYS_STR_DrawOTag "DrawOTag(%08x)...\n"
#endif

#define CLAMP(value, low, high) value < low ? low : (value > high ? high : value)

#define RECT_EQ(r1, r2) \
    (((volatile RECT *)(r1))->x == (r2).x && ((volatile RECT *)(r1))->y == (r2).y && \
     ((volatile RECT *)(r1))->w == (r2).w && ((volatile RECT *)(r1))->h == (r2).h)

#if SYS_PARTS & SYS_A
#if VERSION == 43
static int __ps_libinfo__[2] = {0x25077350, 0x0043539b};
#else
static int __ps_libinfo__[2] = {0x00077350, 0x00440000};
#endif

static gpu jtb = {
    "$Id: sys.c,v 1.140 1998/01/12 07:52:27 noda Exp yos $",
    _addque,
    _addque2,
    _clr,
    _ctl,
    _cwb,
    _cwc,
    _drs,
    _dws,
    _exeque,
    _getctl,
    _otc,
    _param,
    _reset,
    _status,
    _sync,
};
SYS_STATIC gpu *jtbp = &jtb;
int (*GPU_printf)(const char *fmt, ...) = printf;
GpuCtl GEnv = {0};
static int def_width[] = {1024, 1024, 1024};
static int def_height[] = {512, 512, 1024};

int ResetGraph(int mode) {
    switch (mode & 7) {
    case 3:
    case 0:
        printf("ResetGraph:jtb=%08x,env=%08x\n", &jtb, &GEnv);
    case 5:
        memset(&GEnv, 0, sizeof(GEnv));
        ResetCallback();
        GPU_cw((u_long)jtbp & 0xFFFFFF);
        GEnv.version = _reset(mode);
        GEnv.queue_mode = 1;
        GEnv.w = def_width[GEnv.version];
        GEnv.h = def_height[GEnv.version];
        memset(&GEnv.draw, -1, sizeof(DRAWENV));
        memset(&GEnv.disp, -1, sizeof(DISPENV));
        return GEnv.version;
    }
    if (GEnv.level >= 2) {
        GPU_printf("ResetGraph(%d)...\n", mode);
    }
    return jtbp->reset(1);
}

int SetGraphDebug(int level) {
    u_char old = GEnv.level;

    if (GEnv.level = level) {
        GPU_printf("SetGraphDebug:level:%d,type:%d reverse:%d\n", GEnv.level, GEnv.version,
                   GEnv.reverse);
    }
    return old;
}

#ifdef NO_SetGraphQueue
static inline
#endif
    int SetGraphQueue(int mode) {
    u_char old = GEnv.queue_mode;

    if (GEnv.level >= 2) {
        GPU_printf("SetGrapQue(%d)...\n", mode);
    }
    if (mode != GEnv.queue_mode) {
        jtbp->reset(1);
        GEnv.queue_mode = mode;
        DMACallback(2, NULL);
    }
    return old;
}

#ifdef NO_GetGraphDebug
static inline
#endif
    int GetGraphDebug(void) {
    return GEnv.level;
}

u_long DrawSyncCallback(void (*func)()) {
    void (*old)();

    if (GEnv.level >= 2) {
        GPU_printf("DrawSyncCallback(%08x)...\n", func);
    }
    old = GEnv.drawsync_cb;
    GEnv.drawsync_cb = func;
    return (u_long)old;
}

void SetDispMask(int mask) {
    if (GEnv.level >= 2) {
        GPU_printf("SetDispMask(%d)...\n", mask);
    }
    if (mask == 0) {
        memset(&GEnv.disp, -1, sizeof(DISPENV));
    }
    jtbp->ctl(mask ? 0x03000000 : 0x03000001);
}

int DrawSync(int mode) {
    if (GEnv.level >= 2) {
        GPU_printf("DrawSync(%d)...\n", mode);
    }
    return jtbp->sync(mode);
}

SYS_STATIC void checkRECT(const char *log, RECT *r) {
    switch (GEnv.level) {
    case 1:
        if (r->w > GEnv.w || r->w + r->x > GEnv.w || r->y > GEnv.h || r->y + r->h > GEnv.h ||
            r->w <= 0 || r->x < 0 || r->y < 0 || r->h <= 0) {
            GPU_printf("%s:bad RECT", log);
            GPU_printf("(%d,%d)-(%d,%d)\n", r->x, r->y, r->w, r->h);
        }
        break;
    case 2:
        GPU_printf("%s:", log);
        GPU_printf("(%d,%d)-(%d,%d)\n", r->x, r->y, r->w, r->h);
        break;
    }
}

int ClearImage(RECT *rect, u_char r, u_char g, u_char b) {
    checkRECT("ClearImage", rect);
    return jtbp->addque2(jtbp->clr, rect, sizeof(RECT), (b << 0x10) | (g << 8) | r);
}

#ifdef NO_ClearImage2
static inline
#endif
    int ClearImage2(RECT *rect, u_char r, u_char g, u_char b) {
    checkRECT("ClearImage2", rect);
    return jtbp->addque2(jtbp->clr, rect, sizeof(RECT), 0x80000000 | (b << 0x10) | (g << 8) | r);
}

int LoadImage(RECT *rect, u_long *p) {
    checkRECT("LoadImage", rect);
    return jtbp->addque2(jtbp->dws, rect, sizeof(RECT), p);
}

#ifdef NO_StoreImage
static inline
#endif
    int StoreImage(RECT *rect, u_long *p) {
    checkRECT("StoreImage", rect);
    return jtbp->addque2(jtbp->drs, rect, sizeof(RECT), p);
}

SYS_STATIC u_long com[5] = {0x04FFFFFF, 0x80000000};

int MoveImage(RECT *rect, int x, int y) {
    checkRECT("MoveImage", rect);
    if (rect->w == 0 || rect->h == 0) {
        return -1;
    }
    com[2] = LOW(rect->x);
    com[3] = y << 0x10 | (u_short)x;
    com[4] = LOW(rect->w);
    return jtbp->addque2(jtbp->cwc, com, sizeof(com), 0);
}

static u_long nop[5] = {0x04FFFFFF, 0, 0, 0, 0};
static u_long term[4] = {0, 0x80000000};

#ifdef NO_ClearOTag
static inline
#endif
    OT_TYPE *ClearOTag(OT_TYPE *ot, int n) {
    if (GEnv.level >= 2) {
        GPU_printf("ClearOTag(%08x,%d)...\n", ot, n);
    }
    while (--n) {
        setlen(ot, 0);
        setaddr(ot, ot + 1);
        ot++;
    }
    term[0] = ((u_long)nop & 0xFFFFFF) | 0x04000000;
    *ot = (u_long)term & 0xFFFFFF;
    return ot;
}

#ifdef NO_ClearOTagR
static inline
#endif
    OT_TYPE *ClearOTagR(OT_TYPE *ot, int n) {
    if (GEnv.level >= 2) {
        GPU_printf("ClearOTagR(%08x,%d)...\n", ot, n);
    }
    jtbp->otc(ot, n);
    term[0] = ((u_long)nop & 0xFFFFFF) | 0x04000000;
    *ot = (u_long)term & 0xFFFFFF;
    return ot;
}

void DrawPrim(void *p) {
    int len = getlen(p);
    jtbp->sync(0);
    jtbp->cwb((u_long *)&((P_TAG *)p)->r0, len);
}

#ifdef NO_DrawOTag
static inline
#endif
    void DrawOTag(OT_TYPE *p) {
    if (GEnv.level >= 2) {
        GPU_printf("DrawOTag(%08x)...\n", p);
    }
    jtbp->addque2(jtbp->cwc, p, 0, 0);
}

DRAWENV *PutDrawEnv(DRAWENV *env) {
    if (GEnv.level >= 2) {
        GPU_printf("PutDrawEnv(%08x)...\n", env);
    }
    SetDrawEnv2((DR_ENV *)env->dr_env, env);
    termPrim(env->dr_env);
    jtbp->addque2(jtbp->cwc, env->dr_env, sizeof(DR_ENV), 0);
    memcpy(&GEnv.draw, env, sizeof(DRAWENV));
    return env;
}

#ifdef NO_DrawOTagEnv
static inline
#endif
    void DrawOTagEnv(OT_TYPE *p, DRAWENV *env) {
    if (GEnv.level >= 2) {
        GPU_printf("DrawOTagEnv(%08x,&08x)...\n", p, env);
    }
    SetDrawEnv2((DR_ENV *)env->dr_env, env);
    setaddr(env->dr_env, p);
    jtbp->addque2(jtbp->cwc, env->dr_env, sizeof(DR_ENV), 0);
    memcpy(&GEnv.draw, env, sizeof(DRAWENV));
}

#ifdef NO_GetDrawEnv
static inline
#endif
    DRAWENV *GetDrawEnv(DRAWENV *env) {
    memcpy(env, &GEnv.draw, sizeof(DRAWENV));
    return env;
}

static u_short unk_120[2] = {2, 1};
static struct {
    u_short start, end;
} hrange[2][5] = {
    {{0x24E, 0xC4E}, {0x258, 0xC58}, {0x21B, 0xC9B}, {0x267, 0xC67}, {0x26C, 0xC6C}},
    {{0x262, 0xC62}, {0x270, 0xC70}, {0x230, 0xCB0}, {0x27B, 0xC7B}, {0x280, 0xC80}},
};
static u_char hstep[5] = {10, 8, 7, 5, 4};
#endif /* SYS_A */

/* PutDispEnv doesn't match: in the executables it stays in the disassembly,
 * between the module's two parts (SYS_PARTS). This C is one instruction short
 * of 4.3's and 4.4's: the original loads env->pad0 again before its clamps
 * (cc1 here reuses the register, along the path that skips the scaling;
 * reading it through a volatile pointer loads it again, but then the
 * registers of the h_start/h_end arithmetic and the clamps differ), and
 * allocates the commands' constants (0x05000000, ...) to $v0 where cc1 here
 * gives them $v1 or $a1 (its first scheduling pass puts the jtbp load between
 * each constant and its use, so local-alloc gives the constant the second
 * register; without that pass the constant gets $v0). Neither the argument's
 * order, temporaries, a separate function pointer, casts nor the variables'
 * declaration order change it, nor did the permuter (~70k tries). */
#if SYS_PARTS == (SYS_A | SYS_B)
DISPENV *PutDispEnv(DISPENV *env) {
    int h_start, h_end;
    int v_start, v_end;
    int mode;
    int i;

    mode = 0x08000000;
    if (GEnv.level >= 2) {
        GPU_printf("PutDispEnv(%08x)...\n", env);
    }
    jtbp->ctl(0x05000000 | ((env->disp.y & 0x3FF) << 10) | (env->disp.x & 0x3FF));
    if (LOW(GEnv.disp.isinter) != LOW(env->isinter) || !RECT_EQ(&GEnv.disp.disp, env->disp)) {
        env->pad0 = GetVideoMode();
        if (env->pad0 == 1) {
            mode |= 0x8;
        }
        if (env->isrgb24) {
            mode |= 0x10;
        }
        if (env->isinter) {
            mode |= 0x20;
        }
        if (GEnv.reverse) {
            mode |= 0x80;
        }
        if (env->disp.w <= 280) {
        } else if (env->disp.w <= 352) {
            mode |= 1;
        } else if (env->disp.w <= 400) {
            mode |= 0x40;
        } else if (env->disp.w <= 560) {
            mode |= 2;
        } else {
            mode |= 3;
        }
        if (env->disp.h <= (!env->pad0 ? 256 : 288)) {
        } else {
            mode |= 0x24;
        }
        jtbp->ctl(mode);
        env->pad0 = 8;
    }
    if (!RECT_EQ(&GEnv.disp.screen, env->screen) || env->pad0 == 8) {
        env->pad0 = GetVideoMode();
        v_start = env->screen.y + (env->pad0 ? 19 : 16);
        v_end = v_start + (env->screen.h ? env->screen.h : 240);
        if (env->disp.w <= 280) {
            i = 0;
        } else if (env->disp.w <= 352) {
            i = 1;
        } else if (env->disp.w <= 400) {
            i = 2;
        } else if (env->disp.w <= 560) {
            i = 3;
        } else {
            i = 4;
        }
        h_start = hrange[env->pad0][i].start + env->screen.x * hstep[i];
        h_end = hrange[env->pad0][i].end - hrange[env->pad0][i].start;
        if (env->screen.w) {
            h_end = (h_end * env->screen.w) >> 8;
        }
        h_end = h_start + h_end;
        if (env->pad0) {
            h_start = CLAMP(h_start, 540, 3220);
            h_end = CLAMP(h_end, h_start + hstep[i] * 4, 3260);
            v_start = CLAMP(v_start, 19, 303);
            v_end = CLAMP(v_end, v_start + 2, 305);
        } else {
            h_start = CLAMP(h_start, 500, 3250);
            h_end = CLAMP(h_end, h_start + hstep[i] * 4, 3290);
            v_start = CLAMP(v_start, 16, 257);
            v_end = CLAMP(v_end, v_start + 2, 258);
        }
        jtbp->ctl(((h_end & 0xFFF) << 12) | ((h_start & 0xFFF) | 0x06000000));
        jtbp->ctl(((v_end & 0x3FF) << 10) | ((v_start & 0x3FF) | 0x07000000));
    }
    memcpy(&GEnv.disp, env, sizeof(DISPENV));
    return env;
}
#endif

#if SYS_PARTS & SYS_B

#ifdef NO_GetDispEnv
static inline
#endif
    DISPENV *GetDispEnv(DISPENV *env) {
    memcpy(env, &GEnv.disp, sizeof(DISPENV));
    return env;
}

#ifdef NO_GetODE
static inline
#endif
    u_long GetODE(void) {
    return jtbp->status() >> 0x1F;
}

#if VERSION == 43
#ifdef NO_SetTexWindow
static inline
#endif
    void SetTexWindow(DR_TWIN *p, RECT *tw) {
    setlen(p, 2);
    p->code[0] = get_tw(tw);
    p->code[1] = 0;
}
#endif

#ifdef NO_SetDrawArea
static inline
#endif
    void SetDrawArea(DR_AREA *p, RECT *r) {
    setlen(p, 2);
    p->code[0] = get_cs(r->x, r->y);
    p->code[1] = get_ce(r->x + r->w - 1, r->y + r->h - 1);
}

#ifdef NO_SetDrawOffset
static inline
#endif
    void SetDrawOffset(DR_OFFSET *p, u_short *ofs) {
    setlen(p, 2);
    p->code[0] = get_ofs(ofs[0], ofs[1]);
    p->code[1] = 0;
}

#if VERSION == 43
#ifdef NO_SetPriority
static inline
#endif
    void SetPriority(DR_PRIO *p, int pbc, int pbw) {
    u_long data;

    setlen(p, 2);
    data = 0xE6000000;
    if (pbc) {
        data = 0xE6000002;
    }
    p->code[0] = data | (pbw != 0);
    p->code[1] = 0;
}

#ifdef NO_SetDrawStp
static inline
#endif
    void SetDrawStp(DR_STP *p, int pbw) {
    setlen(p, 2);
    p->code[0] = pbw ? 0xE6000001 : 0xE6000000;
    p->code[1] = 0;
}

#ifdef NO_SetDrawMode
static inline
#endif
    void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage, RECT *tw) {
    setlen(p, 2);
    p->code[0] = get_mode(dfe, dtd, (u_short)tpage);
    p->code[1] = get_tw(tw);
}

#endif

void SetDrawEnv(DR_ENV *dr_env_in, DRAWENV *env) {
    RECT rect;
    int offset;
    DR_ENV *dr_env;

    dr_env = dr_env_in;

    dr_env->code[0] = get_cs(env->clip.x, env->clip.y);
    dr_env->code[1] = get_ce(env->clip.w + env->clip.x - 1, env->clip.y + env->clip.h - 1);
    dr_env->code[2] = get_ofs(env->ofs[0], env->ofs[1]);
    dr_env->code[3] = get_mode(env->dfe, env->dtd, env->tpage);
    dr_env->code[4] = get_tw(&env->tw);
    dr_env->code[5] = 0xE6000000;

    offset = 7;
    if (env->isbg) {
        rect.x = env->clip.x;
        rect.y = env->clip.y;
        rect.w = env->clip.w;
        rect.h = env->clip.h;
        rect.w = CLAMP(rect.w, 0, GEnv.w - 1);
        rect.h = CLAMP(rect.h, 0, GEnv.h - 1);
        rect.x -= env->ofs[0];
        rect.y -= env->ofs[1];
        *((u_long *)dr_env + offset++) = 0x60000000 | env->b0 << 0x10 | env->g0 << 8 | env->r0;
        *((u_long *)dr_env + offset++) = LOW(rect.x);
        *((u_long *)dr_env + offset++) = LOW(rect.w);
    }
    setlen(dr_env, offset - 1);
}

SYS_STATIC void SetDrawEnv2(DR_ENV *dr_env_in, DRAWENV *env) {
    RECT rect;
    int offset;
    DR_ENV *dr_env;

    dr_env = dr_env_in;

    dr_env->code[0] = get_cs(env->clip.x, env->clip.y);
    dr_env->code[1] = get_ce(env->clip.w + env->clip.x - 1, env->clip.y + env->clip.h - 1);
    dr_env->code[2] = get_ofs(env->ofs[0], env->ofs[1]);
    dr_env->code[3] = get_mode(env->dfe, env->dtd, env->tpage);
    dr_env->code[4] = get_tw(&env->tw);
    dr_env->code[5] = 0xE6000000;

    offset = 7;
    if (env->isbg) {
        rect.x = env->clip.x;
        rect.y = env->clip.y;
        rect.w = env->clip.w;
        rect.h = env->clip.h;
        rect.w = CLAMP(rect.w, 0, GEnv.w - 1);
        rect.h = CLAMP(rect.h, 0, GEnv.h - 1);
        if ((rect.x & 0x3F) || (rect.w & 0x3F)) {
            rect.x -= env->ofs[0];
            rect.y -= env->ofs[1];
            *((u_long *)dr_env + offset++) = 0x60000000 | env->b0 << 0x10 | env->g0 << 8 | env->r0;
            *((u_long *)dr_env + offset++) = LOW(rect.x);
            *((u_long *)dr_env + offset++) = LOW(rect.w);
        } else {
            *((u_long *)dr_env + offset++) = 0x02000000 | env->b0 << 0x10 | env->g0 << 8 | env->r0;
            *((u_long *)dr_env + offset++) = LOW(rect.x);
            *((u_long *)dr_env + offset++) = LOW(rect.w);
        }
    }
    setlen(dr_env, offset - 1);
}

static u_long get_mode(int dfe, int dtd, int tpage) {
    return (dtd ? 0xE1000200 : 0xE1000000) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
}

static u_long get_cs(short x, short y) {
    x = CLAMP(x, 0, GEnv.w - 1);
    y = CLAMP(y, 0, GEnv.h - 1);
    return 0xE3000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
}

static u_long get_ce(short x, short y) {
    x = CLAMP(x, 0, GEnv.w - 1);
    y = CLAMP(y, 0, GEnv.h - 1);
    return 0xE4000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
}

static u_long get_ofs(short x, short y) {
    return 0xE5000000 | ((y & 0x7FF) << 11) | (x & 0x7FF);
}

static u_long get_tw(RECT *tw) {
    u_long pad[4];

    if (tw != NULL) {
        pad[0] = (tw->x & 0xFF) >> 3;
        pad[2] = (-tw->w & 0xFF) >> 3;
        pad[1] = (tw->y & 0xFF) >> 3;
        pad[3] = (-tw->h & 0xFF) >> 3;
        return 0xE2000000 | (pad[1] << 0xF) | (pad[0] << 0xA) | (pad[3] << 5) | pad[2];
    }
    return 0;
}

static volatile u_long *gp0 = (u_long *)0x1F801810;
static volatile u_long *gp1 = (u_long *)0x1F801814;
static volatile u_long *d2_madr = (u_long *)0x1F8010A0;
static volatile u_long *d2_bcr = (u_long *)0x1F8010A4;
static volatile u_long *d2_chcr = (u_long *)0x1F8010A8;
static volatile u_long *d6_madr = (u_long *)0x1F8010E0;
static volatile u_long *d6_bcr = (u_long *)0x1F8010E4;
static volatile u_long *d6_chcr = (u_long *)0x1F8010E8;
static volatile u_long *d_pcr = (u_long *)0x1F8010F0;

SYS_STATIC u_long _status(void) {
    return *gp1;
}

SYS_STATIC int _otc(u_long *ot, int n) {
    *d_pcr |= 0x08000000;
    *d6_chcr = 0;
    *d6_madr = (u_long)&ot[n - 1];
    *d6_bcr = n;
    *d6_chcr = 0x11000002;
    set_alarm();
    while (*d6_chcr & 0x01000000) {
        if (get_alarm()) {
            return -1;
        }
    }
    return n;
}

SYS_STATIC int _clr(RECT *rect, u_long color) {
    static u_long p0[9];
    static u_long p1[8];

    rect->w = CLAMP(rect->w, 0, GEnv.w - 1);
    rect->h = CLAMP(rect->h, 0, GEnv.h - 1);
    if ((rect->x & 0x3F) || (rect->w & 0x3F)) {
        p0[0] = ((u_long)p1 & 0xFFFFFF) | 0x08000000;
        p0[1] = 0xE3000000;
        p0[2] = 0xE4FFFFFF;
        p0[3] = 0xE5000000;
        p0[4] = 0xE6000000;
        p0[5] = 0xE1000000 | (*gp1 & 0x7FF) | (color >> 0x1F) << 10;
        p0[6] = (color & 0xFFFFFF) | 0x60000000;
        p0[7] = LOW(rect->x);
        p0[8] = LOW(rect->w);
        p1[0] = 0x03FFFFFF;
        p1[1] = _param(3) | 0xE3000000;
        p1[2] = _param(4) | 0xE4000000;
        p1[3] = _param(5) | 0xE5000000;
    } else {
        p0[0] = 0x05FFFFFF;
        p0[1] = 0xE6000000;
        p0[2] = 0xE1000000 | (*gp1 & 0x7FF) | (color >> 0x1F) << 10;
        p0[3] = (color & 0xFFFFFF) | 0x02000000;
        p0[4] = LOW(rect->x);
        p0[5] = LOW(rect->w);
    }
    _cwc(p0);
    return 0;
}

SYS_STATIC int _dws(RECT *rect, u_long *p) {
    int size;
    int n;
    int i;
    int isbg;

    set_alarm();
    isbg = 0;
    rect->w = CLAMP(rect->w, 0, GEnv.w);
    rect->h = CLAMP(rect->h, 0, GEnv.h);
    size = ((rect->w * rect->h) + 1) / 2;
    if (size <= 0) {
        return -1;
    }
    i = size % 16;
    n = size / 16;
    while (!(*gp1 & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    *gp1 = 0x04000000;
    *gp0 = 0x01000000;
    *gp0 = isbg ? 0xB0000000 : 0xA0000000;
    *gp0 = LOW(rect->x);
    *gp0 = LOW(rect->w);
    while (i--) {
        *gp0 = *p++;
    }
    if (n != 0) {
        *gp1 = 0x04000002;
        *d2_madr = (u_long)p;
        *d2_bcr = (n << 0x10) | 0x10;
        *d2_chcr = 0x01000201;
    }
    return 0;
}

SYS_STATIC int _drs(RECT *rect, u_long *p) {
    int size;
    int n;
    int i;

    set_alarm();
    rect->w = CLAMP(rect->w, 0, GEnv.w);
    rect->h = CLAMP(rect->h, 0, GEnv.h);
    size = ((rect->w * rect->h) + 1) / 2;
    if (size <= 0) {
        return -1;
    }
    i = size % 16;
    n = size / 16;
    while (!(*gp1 & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    *gp1 = 0x04000000;
    *gp0 = 0x01000000;
    *gp0 = 0xC0000000;
    *gp0 = LOW(rect->x);
    *gp0 = LOW(rect->w);
    while (!(*gp1 & 0x08000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    while (i--) {
        *p++ = *gp0;
    }
    if (n != 0) {
        *gp1 = 0x04000003;
        *d2_madr = (u_long)p;
        *d2_bcr = (n << 0x10) | 0x10;
        *d2_chcr = 0x01000200;
    }
    return 0;
}

extern u_char ctlbuf[0x100];

SYS_STATIC void _ctl(u_long cmd) {
    *gp1 = cmd;
    ctlbuf[cmd >> 0x18] = cmd;
}

SYS_STATIC int _getctl(int n) {
    return ctlbuf[n];
}

SYS_STATIC int _cwb(u_long *p, int n) {
    *gp1 = 0x04000000;
    while (n--) {
        *gp0 = *p++;
    }
    return 0;
}

SYS_STATIC void _cwc(u_long *p) {
    *gp1 = 0x04000002;
    *d2_madr = (u_long)p;
    *d2_bcr = 0;
    *d2_chcr = 0x01000401;
}

SYS_STATIC int _param(int n) {
    *gp1 = 0x10000000 | n;
    return *gp0 & 0xFFFFFF;
}

volatile int _qin = 0;
volatile int _qout = 0;
extern volatile QueueItem _que[0x40];

SYS_STATIC void _addque(void (*func)(), u_long *param, int arg) {
    _addque2(func, param, 0, arg);
}

SYS_STATIC int _addque2(void (*func)(), void *param, int len, int arg) {
    int i;
    static int i_mask_save = 0;

    set_alarm();
    while (((_qin + 1) & 0x3F) == _qout) {
        if (get_alarm()) {
            return -1;
        }
        _exeque();
    }
    i_mask_save = SetIntrMask(0);
    GEnv.cb_pending = 1;
    if (GEnv.queue_mode == 0 ||
        (_qin == _qout && !(*d2_chcr & 0x01000000) && GEnv.drawsync_cb == NULL)) {
        while (!(*gp1 & 0x04000000)) {
        }
        func(param, arg);
        SetIntrMask(i_mask_save);
        return 0;
    } else {
        DMACallback(2, (void (*)())_exeque);
        if (len) {
            for (i = 0; i < len / 4; i++) {
                _que[_qin].buf[i] = ((u_long *)param)[i];
            }
            _que[_qin].param = _que[_qin].buf;
        } else {
            _que[_qin].param = param;
        }
        _que[_qin].arg = arg;
        _que[_qin].func = func;
        _qin = (_qin + 1) & 0x3F;
        SetIntrMask(i_mask_save);
        _exeque();
        return (_qin - _qout) & 0x3F;
    }
}

SYS_STATIC int _exeque(void) {
    static int i_mask_save = 0;

    if (*d2_chcr & 0x01000000) {
        return 1;
    }
    i_mask_save = SetIntrMask(0);
    while (_qin != _qout && !(*d2_chcr & 0x01000000)) {
        if (((_qout + 1) & 0x3F) == _qin && GEnv.drawsync_cb == NULL) {
            DMACallback(2, NULL);
        }
        while (!(*gp1 & 0x04000000)) {
        }
        _que[_qout].func(_que[_qout].param, _que[_qout].arg);
        _qout = (_qout + 1) & 0x3F;
    }
    SetIntrMask(i_mask_save);
    if (_qin == _qout && !(*d2_chcr & 0x01000000) && GEnv.cb_pending && GEnv.drawsync_cb != NULL) {
        GEnv.cb_pending = 0;
        GEnv.drawsync_cb();
    }
    return (_qin - _qout) & 0x3F;
}

SYS_STATIC inline int _reset(int mode) {
    static int i_mask_save = 0;

    i_mask_save = SetIntrMask(0);
    _qout = 0;
    _qin = _qout;
    switch (mode & 7) {
    case 0:
    case 5:
        *d2_chcr = 0x401;
        *d_pcr |= 0x800;
        *gp1 = 0;
        memset(ctlbuf, 0, sizeof(ctlbuf));
        memset(_que, 0, sizeof(_que));
        break;
    case 1:
    case 3:
        *d2_chcr = 0x401;
        *d_pcr |= 0x800;
        *gp1 = 0x02000000;
        *gp1 = 0x01000000;
        break;
    }
    SetIntrMask(i_mask_save);
    if ((mode & 7) == 0) {
        return _version(mode);
    }
    return 0;
}

SYS_STATIC int _sync(int mode) {
    int n;

    if (mode == 0) {
        set_alarm();
        while (_qin != _qout) {
            _exeque();
            if (get_alarm()) {
                return -1;
            }
        }
        while ((*d2_chcr & 0x01000000) || !(*gp1 & 0x04000000)) {
            if (get_alarm()) {
                return -1;
            }
        }
        return 0;
    }
    n = (_qin - _qout) & 0x3F;
    if (n) {
        _exeque();
    }
    if ((*d2_chcr & 0x01000000) || !(*gp1 & 0x04000000)) {
        return n ? n : 1;
    }
    return n;
}

static int target = 0;
static int nenter = 0;

static inline void set_alarm(void) {
    target = VSync(-1) + 240;
    nenter = 0;
}

static int get_alarm(void) {
    if (target < VSync(-1) || nenter++ > 0xF0000) {
        *gp1;
        printf("GPU timeout:que=%d,stat=%08x,chcr=%08x,madr=%08x\n", (_qin - _qout) & 0x3F, *gp1,
               *d2_chcr, *d2_madr);
        _reset(1);
        return -1;
    }
    return 0;
}

static int _version(int mode) {
    *gp1 = 0x10000007;
    if ((*gp0 & 0xFFFFFF) != 2) {
        *gp0 = (*gp1 & 0x3FFF) | 0xE1001000;
        *gp0;
        return 0;
    }
    if (!(mode & 8)) {
        return 1;
    }
    *gp1 = 0x09000001;
    return 2;
}

#ifdef NO_LoadImage2
static inline
#endif
    int LoadImage2(RECT *rect, u_long *p) {
    checkRECT("LoadImage2", rect);
    set_alarm();
    while ((*d2_chcr & 0x01000000) || !(*gp1 & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(2, dma_callback);
    jtbp->dws(rect, p);
    return 0;
}

#ifdef NO_StoreImage2
static inline
#endif
    int StoreImage2(RECT *rect, u_long *p) {
    checkRECT(SYS_STR_StoreImage, rect);
    set_alarm();
    while ((*d2_chcr & 0x01000000) || !(*gp1 & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(2, dma_callback);
    jtbp->drs(rect, p);
    return 0;
}

#ifdef NO_MoveImage2
static inline
#endif
    int MoveImage2(RECT *rect, int x, int y) {
    checkRECT(SYS_STR_MoveImage, rect);
    set_alarm();
    while ((*d2_chcr & 0x01000000) || !(*gp1 & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(2, dma_callback);
    if (rect->w == 0 || rect->h == 0) {
        return -1;
    }
    com[2] = LOW(rect->x);
    com[3] = y << 0x10 | (u_short)x;
    com[4] = LOW(rect->w);
    jtbp->cwc(com);
    return 0;
}

#ifdef NO_DrawOTag2
static inline
#endif
    int DrawOTag2(OT_TYPE *p) {
    if (GEnv.level >= 2) {
        GPU_printf(SYS_STR_DrawOTag, p);
    }
    set_alarm();
    while ((*d2_chcr & 0x01000000) || !(*gp1 & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(2, dma_callback);
    jtbp->cwc(p);
    return 0;
}

#if VERSION == 43
static
#endif
    void dma_callback(void) {
    DMACallback(2, (void (*)())_exeque);
}

SYS_STATIC void memset(void *ptr, int value, int num) {
    u_char *p = ptr;

    while (num--) {
        *p++ = value;
    }
}

/* Each section's padding to the release's size: .text the release's (8
 * bytes in 4.3's, 4 in 4.4's: SYS_TEXT_PAD), .data and .rodata to 16 bytes.
 * ctlbuf, the padding of the module's .bss to 16 bytes and _que (PsyQ's
 * XBSS, which psylink put right after it) are defined here, the way cc1
 * writes a static without an initializer (.lcomm): cc1 would write ctlbuf
 * after this, at the end, and _que as a common symbol, which ld puts after
 * every object's .bss. */
SDK_PAD(".text", SYS_TEXT_PAD);
SDK_PAD(".data", 12);
SDK_PAD(".rodata", 1);
__asm__("\t.lcomm ctlbuf, 0x100\n"
        "\t.lcomm $Lbss_pad, 8\n"
        "\t.globl _que\n"
        "\t.lcomm _que, 0x1800");
#endif /* SYS_B */

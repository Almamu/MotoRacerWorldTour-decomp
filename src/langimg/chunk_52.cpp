#include "common.h"
#include "psyq.h"
#include "gte.h"
#include "mulshift.h"
#include "match.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/mesh.h"
#include "langimg/camera.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"

/* The display (gDisplayVtable, Display*): its constructor, set-up, environments, the vsync and
 * drawsync callbacks, its frame. One original file (docs/source_files.md), -G0: chunk_51's tail
 * (DisplayInit to DisplaySetup) and the old chunk_52. Its data: gDisplayVtable (.rodata) and the
 * frame's globals (.data). (docs/matching/issue-52-langimg-chunk51.md,
 * docs/matching/issue-53-langimg-chunk52.md) */

extern "C" {
// Read split: arrays of unknown size, used as x[0]
extern int gDrawTime[]; // the last frame's length
extern int D_800B8870[];
extern VSyncHook gVSyncHook[]; // a callback each vsync
extern int gVSyncHookArg[];    // and its argument
void func_80088FD4(void *o);
void func_800A22D8(void);
int func_800794B4(void);
int func_80078B90(void);
int func_80078B98(void);
int func_80078C6C(Display *o);
// The display read as an array (see gPacketNextArr)
extern Display *gDisplayArr[] asm("gDisplay");
// The same two read as arrays: GCC then builds each one's high half in a register of its own
// and loads through %lo (lui, lui, lw, lw) where a plain global is loaded as one lw macro
extern u8 *gPacketStartArr[] asm("gPacketStart");
extern u8 *gPacketNextArr[] asm("gPacketNext");
// The frame's globals as arrays, for DisplayDrawArea's high halves (see gPacketNextArr)
extern s8 gDrawBufferArr[] asm("gDrawBuffer");
extern u_long *gOtArr[] asm("gOt");
extern OtBuffer *gOtBufferArr[] asm("gOtBuffer");
void *malloc(int n);
int func_80088F34(u8 *p);
int func_800AC110(RECT *r, int x, int y);
// A matrix and its translation
// The rotation matrix, as GTE_SET_ROT but through $v0 and $v1 (chunk_56's). The do { } while (0)
// (a macro's usual wrapper) moves func_80079DC0's registers to the original's.
#define GTE_SET_ROT_V(m) \
    do { \
        __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t" \
                         "ctc2 $2, $0\n\tctc2 $3, $1\n\t" \
                         "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t" \
                         "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4" \
                         : \
                         : "r"(m) \
                         : "$2", "$3"); \
    } while (0)
extern MATRIX *D_800C8868; // the camera
void func_80079AE4(MATRIX *m, int scale);
void func_80079C50(MeshQuad *q, SVECTOR *v, u_long code);
}

/* The subclass's constructor as C++, the one function of the game with an exception
 * cleanup: the file is built with -fexceptions (its other functions come out the same), so
 * a throw from the settings' call destroys the base again (_._4A51c, DisplayBaseDelete) and
 * rethrows (__throw, func_800A63D4); terminate (func_800A63DC) if that throws. The table
 * of the two regions is the 8 words at the start of .text (text_table); the frame info
 * GCC adds is dropped (maspsx_plus.py --no-frame-info). The names GCC calls them by are
 * second names for the game's. */
SECOND_NAME("_._4A51c", "DisplayBaseDelete");
SECOND_NAME("__throw", "func_800A63D4");
SECOND_NAME("terminate__Fv", "func_800A63DC");
struct A51c {
    Display m_a;

    A51c() asm("DisplayBaseInit");
    ~A51c();
};
struct F51c : A51c {
    F51c() asm("DisplayInit");
};
// As C++ (a C function can't throw, so no cleanup would be kept)
void Settings51(F51c *o) asm("DisplayDefaults");

F51c::F51c() {
    m_a.m_vt = gDisplayVtable;
    Settings51(this);
}

void DisplayDelete(Display *o, int flags) {
    o->m_vt = gDisplayVtable;
    DisplayClose(o);
    DisplayBaseDelete(o, flags);
}

/* The settings' defaults. The constants go through one variable: the
 * original loads each just before its store, in the same register. */
void DisplayDefaults(Display *o) {
    int v;

    v = 6;
    o->m_08 = v;
    v = 14;
    o->m_y = v;
    v = 1;
    o->m_17C = v;
    o->m_front = 0;
    o->m_x = 0;
    o->m_bg[0] = 0;
    o->m_bg[1] = 0;
    o->m_bg[2] = 0;
    o->m_168 = 0;
    o->m_hook = 0;
    o->m_frameLen = 0;
    o->m_vsync = 0;
    o->m_drawTime = 0;
    v = 2;
    o->m_wait = v;
    o->m_180 = 0;
}

/* The display set up for w by h: two drawing and two display buffers, one
 * above the other up to 256 lines high, in the same place above that
 * (interlaced, 0x15C set). */
int DisplaySetup(Display *o, int a, int w, int h, int e) {
    int r = DisplayBaseSetup((Display *)o, a, w, h, e);

    ResetGraph(3);
    SetGraphDebug(0);
    DisplaySetCallbacks(o);
    if (h <= 256) {
        SetDefDrawEnv(&o->m_draw[0], 0, 0, w, h);
        SetDefDrawEnv(&o->m_draw[1], 0, 256, w, h);
        SetDefDispEnv(&o->m_disp[0], 0, 256, w, h);
        SetDefDispEnv(&o->m_disp[1], 0, 0, w, h);
        o->m_front = 0;
    } else {
        SetDefDrawEnv(&o->m_draw[0], 0, 0, w, h);
        SetDefDrawEnv(&o->m_draw[1], 0, 0, w, h);
        SetDefDispEnv(&o->m_disp[0], 0, 0, w, h);
        SetDefDispEnv(&o->m_disp[1], 0, 0, w, h);
        o->m_front = 1;
    }
    SetVideoMode(1);
    o->m_disp[1].screen.w = 256;
    o->m_disp[0].screen.w = 256;
    o->m_disp[1].screen.h = 256;
    o->m_disp[0].screen.h = 256;
    DisplayApplySettings(o);
    o->m_1C = r;
    return r;
}

/* The draw area's and the display area's origin and colour from the settings. */
void DisplayApplySettings(Display *g) {
    u16 x = g->m_x;
    u16 y = g->m_y;
    u8 a = g->m_180;
    u8 r = g->m_bg[0];
    u8 gr = g->m_bg[1];
    u8 b = g->m_bg[2];

    g->m_disp[1].screen.x = x;
    g->m_disp[0].screen.x = x;
    g->m_disp[1].screen.y = y;
    g->m_disp[0].screen.y = y;
    g->m_draw[1].isbg = a;
    g->m_draw[0].isbg = a;
    g->m_draw[0].r0 = r;
    g->m_draw[0].g0 = gr;
    g->m_draw[0].b0 = b;
    g->m_draw[1].r0 = r;
    g->m_draw[1].g0 = gr;
    g->m_draw[1].b0 = b;
}

int DisplayClose(Display *o) {
    DisplayClearCallbacks(o);
    ResetGraph(3);
    return 1;
}

/* Each vsync: the frame's work, then the user's callback. */
void DisplayOnVSync(void) {
    func_800A22D8();
    if (gVSyncHook[0]) {
        gVSyncHook[0](gVSyncHookArg[0]);
    }
}

/* When drawing ends: how long the frame took. */
void DisplayOnDrawSync(void) {
    gDrawTime[0] = VSync(1) - D_800B8870[0];
}

void DisplaySetCallbacks(Display *o) {
    EnterCriticalSection();
    VSyncCallback(DisplayOnVSync);
    DrawSyncCallback(DisplayOnDrawSync);
    ExitCriticalSection();
}

void DisplayClearCallbacks(Display *o) {
    EnterCriticalSection();
    VSyncCallback(0);
    DrawSyncCallback(0);
    ExitCriticalSection();
}

int DisplayBeginFrame(Display *g) {
    int r;
    int ok = PacketsSet(g->m_packets + g->m_packetsSize * gDrawBufferArr[0], g->m_packetsSize);

    r = 0;
    if (ok) {
        r = func_80088F34((u8 *)&g->m_screens) != 0;
    }
    return r;
}

void DisplaySelectScreen(Display *o, int i) {
    DisplayBaseSelectScreen(o, i);
}

int func_800794B4(void) {
    return 1;
}

void DisplayEndFrame(Display *g) {
    DisplayDrawAreas(g);
    func_80088FD4((u8 *)&g->m_screens);
}

/* The screen cleared, or r; the line at 510 copied to 511. */
int DisplayClear(Display *g, RECT *r) {
    int ok = 1;

    DrawSync(0);
    if (!r) {
        RECT a;

        a.x = 0;
        a.y = 0;
        a.w = g->m_disp[0].disp.w;
        a.h = 0x200;
        ClearImage(&a, 0, 0, 0);
        a.x = 0;
        a.y = 0x1FE;
        a.w = g->m_disp[0].disp.w;
        a.h = 1;
        func_800AC110(&a, 0, 0x1FF);
    } else {
        ClearImage(r, 0, 0, 0);
    }
    DrawSync(0);
    return ok;
}

int DisplayAllocPackets(Display *g, int n) {
    if (g->m_2C < n) {
        u8 *p = (u8 *)malloc(n * 2);

        if (p) {
            g->m_packets = p;
            g->m_packetsSize = n;
        }
    }
    g->m_peak = 0;
    return 1;
}

int DisplayFreePackets(Display *g) {
    DrawSync(0);
    if (g->m_packets) {
        free(g->m_packets);
        g->m_packets = 0;
    }
    g->m_packetsSize = 0;
    return 1;
}

void DisplaySetVSyncHook(Display *o, VSyncHook cb, int arg) {
    EnterCriticalSection();
    gVSyncHook[0] = cb;
    gVSyncHookArg[0] = arg;
    ExitCriticalSection();
}

/* The frame shown: waits for the drawing and the vertical blank, puts the environments of the
 * buffer shown, calls the hook, keeps the primitives' peak size and draws the ordering table;
 * the buffers swapped. */
int DisplayFlip(Display *d) {
    int ok;
    int n;
    OtBuffer *o;

    DrawSync(0);
    ok = 1;
    if (d->m_17C) {
        n = d->m_wait == ok ? 0 : d->m_wait;
    } else {
        n = 0;
    }
    n = VSync(n);
    d->m_vsync = n;
    d->m_frameLen = d->m_wait * 312;
    if (d->m_frameLen < n) {
        d->m_frameLen = (n + 311) / 312 * 312;
    }
    d->m_drawTime = gDrawTime[0];
    PutDrawEnv(&d->m_draw[gDrawBufferArr[0]]);
    PutDispEnv(&d->m_disp[gDrawBufferArr[0]]);
    o = d->m_screens.m_30;
    if (d->m_hook) {
        ok = d->m_hook(d->m_hookArg);
    }
    if (ok && o) {
        int t = gPacketNextArr[0] - gPacketStartArr[0];
        OtBufferVtEntry *v;

        if (d->m_peak < t) {
            d->m_peak = t;
        }
        v = &o->m_vt[7];
        DrawOTag((u_long *)v->m_func((u8 *)o + v->m_delta));
    }
    gDrawBufferArr[0] ^= 1;
    return 1;
}

void DisplayDrawAreas(Display *g) {
    int i;

    for (i = 0; i < g->m_screens.m_n; i++) {
        Screen *e = ScreenListGet(&g->m_screens, i);

        if (e->m_48) {
            Display *y = gDisplayArr[0];

            y->m_vt[14].m_func((char *)y + y->m_vt[14].m_delta, i);
            {
                int a0 = e->x, a1 = e->y, a2 = e->w, a3 = e->h;

                DisplayDrawArea(g, a0, a1, a2, a3);
            }
        }
    }
}

// Links packet p in at ordering table entry ot (ui.h's ADD_PRIM)
#define ADD_PRIM52(ot, p) \
    { \
        u_long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    }
// Entry z of ordering table ot. Through an inline, z is computed before it's scaled (written
// out, GCC folds the -1 into the address)
static inline u_long *OtAt52(u_long *ot, int z) {
    return ot + z;
}
#define OT_LAST52 OtAt52(gOtArr[0], gOtBufferArr[0]->m_len + gOtBufferArr[0]->m_margin - 1)

/* The drawing area set: its corners (in the buffer drawn to, unless 0x15C is set) as two
 * packets at the ordering table's end. */
// The drawing area's two packets (0xE3 and 0xE4), linked at the frame's ordering table entry
// or the last. The first branch's tag constant pinned to the register the original gives it
// ($a2, group D56; the second branch's needs no pin since group D82). A workaround in both branches: OPAQUE on the second packet's pointer after its end
// is stored. CSE then no longer has gPacketNext in the pointer's register, so the second link's
// input and the last step stay loads of gPacketNext, which reload_cse makes copies of the
// register holding it (the original's addu $t6, $a1, $zero and addu $v1, $t6, $zero). Nothing
// reads the pointer after the asm, so flow deletes the asm before reload (group D82).
void DisplayDrawArea(Display *g, int x, int y, int w, int h) {
    int buf = gDrawBufferArr[0];
    int x1 = x + w - 1;
    int y1 = y + h - 1;
    u_long *p;

    if (!g->m_front) {
        register u_long tag asm("$6") = 0x01000000;
        p = (u_long *)gPacketNextArr[0];
        p[0] = tag;
        p[1] = 0xE3000000 | (((y + (buf << 8)) & 0x3FF) << 10) | (x & 0x3FF);
        ADD_PRIM52(OtAt52(gOtArr[0], gOtBufferArr[0]->m_len + gOtBufferArr[0]->m_margin - 1),
                   gPacketNextArr[0]);
        u_long *q1 = (u_long *)gPacketNextArr[0];
        q1[2] = tag;
        q1 += 2;
        q1[1] = 0xE4000000 | (((y1 + (buf << 8)) & 0x3FF) << 10) | (x1 & 0x3FF);
        gPacketNextArr[0] = (u8 *)q1;
        OPAQUE(q1);
        ADD_PRIM52(OtAt52(gOtArr[0], gOtBufferArr[0]->m_len + gOtBufferArr[0]->m_margin - 1),
                   gPacketNextArr[0]);
        gPacketNextArr[0] += 8;
    } else {
        u_long tag2 = 0x01000000;
        p = (u_long *)gPacketNextArr[0];
        p[0] = tag2;
        p[1] = 0xE3000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
        ADD_PRIM52(OT_LAST52, gPacketNextArr[0]);
        u_long *q2 = (u_long *)gPacketNextArr[0];
        q2[2] = tag2;
        q2 += 2;
        q2[1] = 0xE4000000 | ((y1 & 0x3FF) << 10) | (x1 & 0x3FF);
        gPacketNextArr[0] = (u8 *)q2;
        OPAQUE(q2);
        ADD_PRIM52(OT_LAST52, gPacketNextArr[0]);
        gPacketNextArr[0] += 8;
    }
}

/* The display's frame is a -G0 file, as the original was (no $gp in its
 * code; func_80079AE4 on, chunk_52a, isn't), so its initialized globals are
 * .data before the libraries' (0x800B8868), not the per-file small data
 * (docs/data_map.md, ".bss"). */
extern "C" {
s8 gDrawBuffer_def asm("gDrawBuffer") = 0;           // frame.h's: the buffer drawn into, 0 or 1
int gDrawTime_def[1] asm("gDrawTime") = {0};         // the last frame's length
int D_800B8870_def[1] asm("D_800B8870") = {0};       // when the last frame started
VSyncHook gVSyncHook_def[1] asm("gVSyncHook") = {0}; // a callback each vsync
int gVSyncHookArg_def[1] asm("gVSyncHookArg") = {0}; // and its argument
}

/* The display's vtable, read-only data (.rodata, 0x800B77E0), unlike the
 * vtables of the -G8 files' per-file data. */
extern "C" {
const VtEntry gDisplayVtable_def[15] asm("gDisplayVtable") = {
    VT_NONE,
    VT_FUNC(DisplayDelete),
    VT_FUNC(DisplaySetup),
    VT_FUNC(DisplayClose),
    VT_FUNC(DisplayClear),
    VT_FUNC(DisplayBeginFrame),
    VT_FUNC(DisplayEndFrame),
    VT_FUNC(func_800794B4),
    VT_FUNC(DisplayFlip),
    VT_FUNC(func_80078B90),
    VT_FUNC(func_80078B98),
    VT_FUNC(func_80078C6C),
    VT_FUNC(DisplayAllocPackets),
    VT_FUNC(DisplayFreePackets),
    VT_FUNC(DisplaySelectScreen),
};
}

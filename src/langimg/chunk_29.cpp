#include "common.h"
#include "langimg/font.h"
#include "psyq.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/loading.h"
#include "langimg/timer.h"
#include "langimg/gamestate.h"
#include "langimg/cobjet.h"
#include "langimg/mr3.h"
#include "langimg/vtable.h"

void MatRotationYV(MATRIX *m, MATRIX *s) __asm__("MatRotationY");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)

/* Classes on Cobjet and CName, their globals (docs/matching/issue-30-langimg-chunk29.md) */

extern "C" {
struct Tab29 {
    u8 m_00[0x3F8];
    int m_3F8[2];
    int m_400[2];
    int m_408[2];
    int m_410[2];
    int m_418[2];
    int m_420[2];
    int m_428[2];
};
// An object on Cobjet: its vtable at 0x50
struct Obj29 {
    u8 m_00[0x50];
    void *m_50;
};
// An object on CName: its flags at 4, its vtable at 8
struct Named29 {
    u8 m_00[4];
    int m_04;
    void *m_08;
};
// A global object's vtable, at 0x10
struct Glob29 {
    int m_00[4];
    void *m_10;
};
extern int D_800CB2D0; // how many times constructed
extern int D_800CB2D8, D_800CB2DC, D_800CB2E0, D_800CB2E4;
extern int D_800C6488, D_800C64B0; // vtables
extern int D_800C6508;             // a vtable
// module.h's gModuleRunner declared small (an int): its address is one la, as chunk_26's
extern int gModuleRunnerS __asm__("gModuleRunner");
extern int D_800D5FCC;
void CobjetDtor29(void *o, int f) asm("_._6Cobjet");
void CNameDtor29(void *o, int f) asm("_._5CName");
int func_8004B480(void);
int func_8004B900(int a, int b);
void func_8004BEE0(void);
int func_8004C0E4(void);
int func_8004C0EC(void);
int func_8004C0F4(void);
int func_8004C0FC(void);
void func_8004C184(Named29 *o, int f);
void func_8004C3FC(Tab29 *t, int i, int a, int b, int c);
void func_8004C420(Tab29 *t, int i, int v);
// A player's state
struct Ply29 {
    MATRIX m_00; // its view
    u8 m_20[0xD8];
    Vector3 m_F8; // where it looks from
    u8 m_104[0x18];
    Vector3 m_11C;
    u8 m_128[0x18];
    int m_140;
    int m_144;
    u8 m_148[8]; // with m_150, a vector (func_8004CEFC)
    int m_150;
    int m_154; // a choice, 0 to 5
    u8 m_158[0x38];
    int m_190;
};
// An entry's m_28, its m_31C and its two flag bytes at 0x188 as one, as chunk_29 reads them
#define LP29(e) ((Lp29 *)(e)->m_28)
#define VIEW29(e) ((int *)(e)->m_31C)
#define FLAGS188_29(e) (*(u16 *)&(e)->m_188)
struct Lp29 {
    u8 m_00[0xC];
    s8 m_0C;
};
struct Cur29 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x2C];
    MATRIX *m_34;
    u8 m_38[0x24];
    int m_5C; // its target, or -1
    u8 m_60[0x1C0];
    int m_220;
};
// The scene's objects
struct Objs29 {
    void **m_00;
};
extern int *D_800CB2F8;
extern char *D_800C9E94; // a table of names
extern char D_800D4798;
extern int D_800CB2C0;
char *strcat(char *d, const char *s);
void func_80054744(CModuleMr3 *g, char *s, int t, int i, int a, int c, int d);
int func_8004C1BC(CModuleMr3 *g, int i, int k);
// A bike's model: its matrix at 0x34
struct Body29 {
    u8 m_00[0x34];
    MATRIX *m_34;
    u8 m_38[0x21];
    s8 m_59;
    u8 m_5A[0x3BD];
    u8 m_417;
};
extern int *D_800CB2F4;
void CockpitResetPose(int *a, RaceEntry *b);
void *func_8008C500(int a, CModuleMr3 *g, int b, RaceEntry *k, void *e);
void *func_8008C678(int a, CModuleMr3 *g, Vector3 *v, int n);
void func_8008BCB0(void *c, Ply29 *p, Body29 *m, RaceEntry *b, Vector3 *v, CModuleMr3 *g);
int func_8004CB5C(CModuleMr3 *g, int i);
void func_8004F0C4(CModuleMr3 *g, int i);
void func_80078280(Ply29 *p);
void func_8004C4E4(CModuleMr3 *g, int i, int c);
void func_8004C764(CModuleMr3 *g, int i);
void func_8004C38C(CModuleMr3 *g);
void func_8004C7EC(CModuleMr3 *g);
char *func_8004B96C(int k);
void func_8004C430(CModuleMr3 *g, int i);
void func_8004CD5C(CModuleMr3 *g, int i);
void func_8004CEFC(CModuleMr3 *g, int i);
void func_80078458(Ply29 *p, Vector3 *at);
extern int D_800CB2F0;
void func_8004FE38(void *a, Ply29 *p, int c);
int func_8004B844(int a, int b);
// A scale's four weights for each of its kinds, and its sizes
struct Sc29 {
    u8 m_00[8];
    short m_08[4];
    short m_10[4];
    short m_18[4];
    short m_20[4];
    int m_28[4];
    int m_38; // the kind
};
int func_8004C02C(Sc29 *o);
int func_8004BF30(Sc29 *o, int x, int y, int z);
void func_8004C870(CModuleMr3 *g, int i, RaceEntry *b);
extern int D_800CB3BC;
int func_80052120(int a);
int func_8004C9D0(CModuleMr3 *g, int i);
}

extern "C" {
// A player of the race (8 bytes)
struct Seat29 {
    u8 m_00; // its colour
    u8 m_01[3];
    int m_04; // 1 a player, 3 a computer's, 2 a ghost, 0 none
};
extern Seat29 gGameSeats[1]; // 5 of them, declared 8 bytes long (-G8: the index added first)
extern u8 D_800D5F50[8];     // a colour by seat, 4 bytes each, declared 8 bytes long
extern int D_800CB2C4, D_800CB2C8, D_800CB2CC;
extern int D_800D5F34, gGameTrack, D_800D5F3C, gGameMode, D_800D5F44, D_800D5F48;
int func_80050E88(int i);
int func_8004B4B0(void);
}

extern "C" {
// chunk_31's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_31(void *a, short *v);
void func_8004D300(CModuleMr3 *g, int i);
}

// The race's seats from the mode. The 1 is a local (one) set before func_80050E88 and stored
// by the first switch's case 0, so the compare with 1 takes its saved register. The colours'
// loop has a counter of its own (j): with i's pseudo the three pointers' registers were
// the other way round. The original loads D_800D5F34 again in each pass of that loop, as if
// the byte store could alias it; read through a volatile (a workaround, the source's form not
// found: GCC hoists the product otherwise).
int func_8004B4B0(void) {
    int n1, n2, n3;
    int i, m;
    int one;

    one = 1;
    func_800A0CBC((GameState *)&gGameStateSmall);
    D_800CB2CC = func_80050E88(gGameTrack);
    n1 = 0;
    n3 = 0;
    D_800CB2C8 = D_800D5F44;
    n2 = 0;
    switch (D_800D5F3C) {
    case 0:
        n1 = one;
        break;
    case 1:
        n1 = 2;
        break;
    }
    switch (gGameMode) {
    case 5:
        D_800CB2C8 = 1;
        n1 = 1;
        if (D_800D5F3C == n1) {
            D_800CB2C4 = 2;
            n2 = 1;
        } else {
            D_800CB2C4 = n1;
        }
        break;
    case 6:
        D_800CB2C4 = 0x100;
        n1 = 1;
        n2 = 1;
        break;
    case 9:
        D_800CB2C4 = 2;
        n1 = 1;
        n2 = 1;
        break;
    case 1:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 0x80;
        } else {
            D_800CB2C4 = 0x40;
            n3 = 1;
        }
        break;
    case 3:
    case 7:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 0x80;
            break;
        }
    case 8:
        D_800CB2C4 = 0x40;
        n3 = 4;
        break;
    case 4:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 0x80;
        } else {
            n3 = D_800D5F48;
            D_800CB2C4 = 0x40;
        }
        break;
    case 2:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 8;
        } else {
            D_800CB2C4 = 4;
        }
        break;
    case 0:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 0x20;
        } else {
            D_800CB2C4 = 0x10;
        }
        break;
    default:
        D_800CB2C4 = 0;
        break;
    }
    D_800D5F48 = n3;
    i = 0;
    {
        int k1 = n1 - 1, k3 = n3 - 1, k2 = n2 - 1;

        for (; k1 >= 0; k1--) {
            do {
                gGameSeats[i++].m_04 = 1;
            } while (0);
        }
        for (; k2 >= 0; k2--) {
            gGameSeats[i++].m_04 = 3;
        }
        for (; k3 >= 0; k3--) {
            gGameSeats[i++].m_04 = 2;
        }
    }
    for (; i < 5; i++) {
        gGameSeats[i].m_04 = 0;
    }
    m = 8;
    if ((u32)(D_800CB2CC - 3) < 2 || D_800CB2CC == 6) {
        m = 1;
    }

    {
        int j = 0;

        do {
            gGameSeats[j].m_00 = ((u8(*)[4])D_800D5F50)[j][0] + m * *(volatile int *)&D_800D5F34;
            j++;
        } while (j < n1);
    }
    D_800CB2C0 = 0;
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 1, -1, 8, &D_800CB2D8, 16, 18, 0);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 16, 2, &D_800CB2C0, 7);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 18, 1, &D_800CB2C0, 0);
    return 1;
}

int func_8004B844(int a, int b) {
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, a);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, b);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 1, -1, 8, 0);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x11, 2, &D_800CB2C0, 7);
    D_800D5FCC = 0;
    return 1;
}

int func_8004B900(int a, int b) {
    int r;

    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, a);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, b);
    r = func_8004B480();
    D_800D5FCC = 1;
    return r;
}

/* "Data\\Final\\", a name from the table, ".bs". */
char *func_8004B96C(int k) {
    char *b = &D_800D4798;
    char *n = (&D_800C9E94)[k];

    memcpy(&D_800D4798, "Data\\Final\\", 12);
    strcat(b, n);
    strcat(b, ".bs");
    return b;
}

// The display's vtable entries called with no argument
struct VtE29 {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};
// A virtual call of the display by the vtable's offset
#define VCALL29(o, off) \
    (((VtE29 *)((u8 *)(o)->m_vt + (off))) \
         ->m_func((u8 *)(o) + ((VtE29 *)((u8 *)(o)->m_vt + (off)))->m_delta))
#define VCALL29A(o, off, v) \
    (((DisplayVtEntry *)((u8 *)(o)->m_vt + (off))) \
         ->m_func((u8 *)(o) + ((DisplayVtEntry *)((u8 *)(o)->m_vt + (off)))->m_delta, v))
// A record: five best times with their names, and the best lap's
struct Best29 {
    int m_00;
    struct {
        int m_time;
        char m_name[8];
    } m_04[5];
    int m_40;
    char m_44[0x54];
};
struct Fonts29 {
    u8 m_00[0x4C];
    void *m_4C;
    u8 m_50[0x74];
    void *m_C4;
};
extern "C" {
extern Fonts29 D_800CC030;
extern Best29 gGameRecords[], D_800D53E0[];
extern int gGameRecordsSmall asm("gGameRecords");
extern int D_800D53E0s asm("D_800D53E0");
extern int gGameMode;
extern char D_800C6454[], D_800C6464[], D_800C6470[], D_800C647C[];
int sprintf(char *buf, const char *fmt, ...);
void func_8004BA04(int a);
}

// The records' formats, named: func_8004BA04 reads two of them twice, and the
// data has each once (the file's literals aren't merged)
char D_800C6454[] = "%02d:%02d:%02d";
char D_800C6464[] = "       %02d";
char D_800C6470[] = "--:--:--";
char D_800C647C[] = "       --";

// The text's colour, set if it changed
static inline void Colour29(int c) {
    if (gFontColour != c) {
        gFontColour = c;
        FontSetColour();
    }
}

/* The course's records shown: the five best times with their names, and
 * the best lap's unless the course has none; or, with a, nothing. */
void func_8004BA04(int a) {
    if (D_800D5FCC && !a) {
        char *name = func_8004B96C(gGameTrack);
        void *font = D_800CC030.m_C4;
        Display *d = gDisplay;
        Best29 *b;
        int i;
        char buf[0x38];

        if (!font) {
            font = D_800CC030.m_4C;
        }
        VCALL29(d, 0x40);
        ShowPicture(0, name);
        VCALL29(d, 0x28);
        if (gGameMode == 4) {
            b = &((Best29 *)&gGameRecordsSmall)[gGameTrack];
        } else {
            b = &((Best29 *)&D_800D53E0s)[gGameTrack];
        }
        gFontFlags = 0;
        if (gFontMode != 8 || gFontGrey) {
            gFontMode = 8;
            gFontGrey = 0;
            FontSetColour();
        }
        VCALL29A(gDisplay, 0x70, 0);
        for (i = 0; i < 5; i++) {
            int t;

            Colour29(0xFFFF);
            char *n;

            // The do keeps CSE from sharing i * 12 with the time's address, so each gets a
            // pointer of its own, and puts the name's pointer below i in allocation order
            do {
                n = b->m_04[i].m_name;
            } while (0);
            FontDrawText(font, n, 0x1E, i * 10 + 0x5B);
            Colour29(0xFFFFFF);
            t = b->m_04[i].m_time;
            if (t != -1) {
                if (gGameTrack != 13) {
                    int m, s, c;

                    TimeSplit(t, &m, &s, &c);
                    sprintf(buf, D_800C6454, m, s, c);
                } else {
                    sprintf(buf, D_800C6464, t);
                }
                if (!i) {
                    Colour29(0xFF);
                }
            } else if (gGameTrack != 13) {
                sprintf(buf, D_800C6470);
            } else {
                sprintf(buf, D_800C647C);
            }
            FontDrawText(font, buf, 0x46, i * 10 + 0x5B);
        }
        if (gGameTrack != 13 && gGameTrack != 11 && gGameTrack != 12) {
            Colour29(0xFFFF);
            FontDrawText(font, b->m_44, 0x1E, 0xAA);
            if (b->m_40 != -1) {
                int m, s, c;

                TimeSplit(b->m_40, &m, &s, &c);
                sprintf(buf, D_800C6454, m, s, c);
            } else {
                sprintf(buf, D_800C6470);
            }
            Colour29(0xFFFFFF);
            FontDrawText(font, buf, 0x46, 0xAA);
        }
        VCALL29(d, 0x30);
        VCALL29(d, 0x38);
        VCALL29(d, 0x40);
        VCALL29(d, 0x28);
        VCALL29(d, 0x30);
        VCALL29(d, 0x38);
        VCALL29(d, 0x40);
    } else {
        ShowPicture(1, 0);
    }
}

/* A global object constructed once: its base's vtable, its fields, its own vtable. */
void func_8004BEE0(void) {
    if (++D_800CB2D0 == 1) {
        Glob29 *g = (Glob29 *)&D_800CB2D8;

        g->m_10 = &D_800C64B0;
        D_800CB2D8 = 0;
        D_800CB2DC = 0;
        D_800CB2E0 = 0;
        D_800CB2E4 = 0;
        g->m_10 = &D_800C6488;
    }
}

// The scale's start: its size times 281/256, doubled
static inline int Base29(Sc29 *o) {
    return o->m_28[o->m_38] * 281 / 256 * 2;
}

// A kind's third weight times 31 (an inline of its own: the original reads it
// through a copy of the column's address)
static inline int W18_29(Sc29 *o, int k) {
    return o->m_18[k] * 31;
}

// Its length: the kind's weighted sum (doubled past the first kind), plus the start
static inline int Len29(Sc29 *o) {
    int k = o->m_38;
    int t = (o->m_08[k] * 15 + W18_29(o, k)) * 4 + o->m_10[k] * 72 + o->m_20[k] * 146;
    int b = Base29(o);

    return (k ? t * 2 : t) + b;
}

/* x placed on the scale, in steps of y. */
int func_8004BF30(Sc29 *o, int x, int y, int z) {
    int b = Base29(o);

    x -= b;
    return x / z * y / ((Len29(o) - b) / z + 1);
}

int func_8004C02C(Sc29 *o) {
    return Len29(o);
}

int func_8004C0E4(void) {
    return 1;
}

int func_8004C0EC(void) {
    return 1;
}

int func_8004C0F4(void) {
    return 1;
}

int func_8004C0FC(void) {
    return 1;
}

// The objects as this chunk reads them
#define OBJ29(o) ((Obj29 *)(void *)(o))
#define NAMED29(o) ((Named29 *)(void *)(o))

void CobjetVFontsDelete(CobjetVFonts *o, int f) {
    OBJ29(o)->m_50 = gCobjetVFontsVtable;
    CobjetDtor29(o, f);
}

void CobjetHudDelete(CobjetHud *o, int f) {
    CobjetDtor29(o, f);
}

void Cobjet2dVFontsDelete(Cobjet2dVFonts *o, int f) {
    NAMED29(o)->m_08 = &D_800C6508;
    NAMED29(o)->m_04 &= ~0x7FF;
    CNameDtor29(o, f);
}

void func_8004C184(Named29 *o, int f) {
    o->m_08 = &D_800C6508;
    o->m_04 &= ~0x7FF;
    CNameDtor29(o, f);
}

static inline s8 *Picks29(CModuleMr3 *g) {
    return g->m_470;
}

int func_8004C1BC(CModuleMr3 *g, int i, int k) {
    Display *r = DisplayTableGetDisplay(&gDisplayTable, g->m_display);
    s8 *pk = Picks29(g) + i;
    RaceEntry *b;

    if (*pk != (s8)-1) {
        b = &g->m_race->m_entries[*pk];
        b->m_43 = -1;
        b->m_38 = 0x110;
    }
    *pk = k;
    g->m_468[i] = -1;
    if (k >= 0) {
        Screen *e;

        b = &g->m_race->m_entries[k];
        e = ScreenListGet(&r->m_screens, g->m_BC[i]);
        if (e && e->m_48) {
            b->m_43 = i;
            b->m_38 = e->m_4C;
        } else {
            b->m_38 = 0x110;
        }
    } else {
        b = 0;
    }
    if (b) {
        if (b->m_34 != -1) {
            g->m_race->m_1E14[i] = 0;
        } else {
            g->m_race->m_1E14[i] = b->m_34;
        }
        g->m_race->m_1E1C[i] = -1;
        if (g->m_race->m_00 & 0xA8) {
            char buf[2];

            buf[0] = k + '1';
            buf[1] = 0;
            func_80054744(g, buf, 3000, i, 4, 0xFFFF, 4);
        }
    }
    return 1;
}

void func_8004C38C(CModuleMr3 *g) {
    int i;

    for (i = 1; i >= 0; i--) {
        func_8004C764(g, i);
    }
    if (g->m_30C != -1 && !g->m_304) {
        func_8004C4E4(g, 0, g->m_30C);
        g->m_30C = -1;
    }
}

void func_8004C3FC(Tab29 *t, int i, int a, int b, int c) {
    t->m_400[i] = a;
    t->m_408[i] = b;
    t->m_410[i] = c;
}

void func_8004C420(Tab29 *t, int i, int v) {
    t->m_3F8[i] = v;
}

/* The player's choice stepped back (from 0 to 5), unless their bike is busy. */
void func_8004C430(CModuleMr3 *g, int i) {
    if (g->m_kind == 0x10 && !g->m_304) {
        int k = g->m_470[i];
        Race *r = g->m_race;
        RaceEntry *b = 0;

        if (k >= 0) {
            b = &r->m_entries[k];
        }
        if (!FLAGS188_29(b)) {
            Ply29 *p = (Ply29 *)g->m_43C[i];

            if (--p->m_154 < 0) {
                p->m_154 = 5;
            }
            func_8004C4E4(g, i, p->m_154);
        }
    }
}

void func_8004C4E4(CModuleMr3 *g, int i, int c) {
    Ply29 *p = (Ply29 *)g->m_43C[i];
    int k = g->m_470[i];
    Race *r = g->m_race;
    RaceEntry *b = 0;
    int m;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    if (c >= 0) {
        m = 5;
        if (c < 6) {
            m = c;
        }
    } else {
        m = 0;
    }
    p->m_154 = m;
    switch (m) {
    case 1:
        p->m_190 = 0x1AE1;
        b->m_320 = m;
        b->m_322 = 0;
        if (VIEW29(b) && *VIEW29(b) && g->m_race->m_10->m_state != 5 &&
            g->m_race->m_10->m_state != 6) {
            CockpitResetPose(VIEW29(b), b);
            break;
        }
        p->m_154 = 0;
    case 0:
        p->m_190 = 0x1AE1;
        b->m_322 = 1;
        b->m_320 = 0;
        if ((u32)(g->m_race->m_10->m_state - 5) >= 2) {
            break;
        }
        p->m_154 = 5;
    default:
        func_8004C420((Tab29 *)g, i, D_800CB2F8[p->m_154]);
        p->m_190 = D_800CB2F4[p->m_154];
        b->m_320 = 0;
        b->m_322 = 0;
        break;
    case 2:
        func_8004C420((Tab29 *)g, i, D_800CB2F8[2]);
        p->m_190 = D_800CB2F4[2];
        b->m_320 = 0;
        b->m_322 = 0;
        break;
    }
    {
        Body29 *m2 = (Body29 *)b->m_bike;

        if (m2->m_59) {
            m2->m_417 = 0;
        }
    }
    p->m_144 = ((Tab29 *)g)->m_408[i] * 652;
    p->m_150 = -((Tab29 *)g)->m_3F8[i];
    g->m_438[i] = 1;
    if (b->m_189) {
        u8 a = b->m_320;
        u8 d = b->m_322;

        b->m_320 = 0;
        b->m_322 = 0;
        b->m_321 = a;
        b->m_323 = d;
    }
}

void func_8004C764(CModuleMr3 *g, int i) {
    Ply29 *p = (Ply29 *)g->m_43C[i];

    func_80078280(p);
    func_8004C420((Tab29 *)g, i, D_800CB2F8[p->m_154]);
    func_8004C3FC((Tab29 *)g, i, *(int *)((u8 *)g->m_race->m_10 + 0x55C), 0, 0);
}

void func_8004C7EC(CModuleMr3 *g) {
    int i;

    if (DisplayTableGetDisplay(&gDisplayTable, g->m_display)) {
        for (i = 0; i < 2; i++) {
            g->m_488[i].b0 = 0;
            func_8004F0C4(g, i);
        }
    }
}

/* The player's state from their bike: 9 when it can go on, else 7, 8 or 1; 0 when it isn't racing. */
void func_8004C870(CModuleMr3 *g, int i, RaceEntry *b) {
    if (b->m_320) {
        if (((b->m_flags << 26) >> 27) == 1 && b->m_28 && LP29(b)->m_0C && !FLAGS188_29(b)) {
            g->m_430[i] = 9;
        } else {
            g->m_430[i] = 7;
        }
    } else if (b->m_322) {
        if (((b->m_flags << 26) >> 27) == 1 && b->m_28 && LP29(b)->m_0C && !FLAGS188_29(b)) {
            g->m_430[i] = 9;
        } else {
            g->m_430[i] = 8;
        }
    } else if (((b->m_flags << 26) >> 27) == 1) {
        if (b->m_28) {
            if (LP29(b)->m_0C && !FLAGS188_29(b)) {
                g->m_430[i] = 9;
            } else {
                g->m_430[i] = 1;
            }
        }
    } else {
        g->m_474[i] = (int)b->m_bike;
        g->m_430[i] = 0;
    }
}

int func_8004C9D0(CModuleMr3 *g, int i) {
    int r = 1;
    int k = g->m_470[i];
    Race *rc = g->m_race;
    RaceEntry *b = 0;
    int x;
    Cur29 *c;

    if (k >= 0) {
        b = &rc->m_entries[k];
    }
    x = func_80052120(g->m_494);
    if (i == 0 && (c = *(Cur29 **)g->m_464) && (g->m_race->m_1E08 == 1 || (c->m_04 & 0x200))) {
        g->m_430[0] = 3;
    } else if (i == 0 && (g->m_304 || ((D_800CB3BC || x) && !(g->m_race->m_00 & 0xA8) &&
                                       g->m_race->m_00 != 2))) {
        g->m_430[i] = 5;
    } else {
        // A workaround (the permuter): the last test in a do/while (0)
        do {
            if ((g->m_race->m_00 & 0xA8) || i == 0) {
                func_8004C870(g, i, b);
            } else {
                r = 0;
            }
        } while (0);
    }
    return r;
}

// The identity, rows from the diagonal out (chunk_48's IdentMat48)
static inline void IdentMat29(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[1][1] = 0x1000;
    m->m[2][2] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

static inline void ZeroVec29(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

int func_8004CB5C(CModuleMr3 *g, int i) {
    int r = 0;
    int k = g->m_470[i];
    Race *rc = g->m_race;
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &rc->m_entries[k];
    }
    if (b) {
        Body29 *m = (Body29 *)b->m_bike;

        if (m) {
            Ply29 *p = (Ply29 *)g->m_43C[i];
            void *c;
            Vector3 v;

            if (rc->m_sections.m_count) {
                c = func_8008C500(g->m_458, g, gTimerRunTime, b, &rc->m_sections);
            } else {
                int n = 0;

                v = *(Vector3 *)m->m_34->t;
                if (b->m_player.m_on && b->m_3DD >= 26) {
                    n = b->m_3DD - 25;
                }
                c = func_8008C678(g->m_458, g, &v, n);
            }
            if (c) {
                v = *(Vector3 *)m->m_34->t;
                func_8008BCB0(c, p, m, b, &v, g);
                r = 1;
            }
            if (g->m_45C != c) {
                g->m_438[i] = 1;
            }
            g->m_45C = c;
            if (!r) {
                IdentMat29(&p->m_00);
                ZeroVec29(&p->m_F8);
                func_8004C870(g, i, b);
            }
        }
    }
    return r;
}

static inline void VecCopyL29(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

void func_8004CD5C(CModuleMr3 *g, int i) {
    Cur29 *c = ((Cur29 **)g->m_464)[i];
    Ply29 *p = (Ply29 *)g->m_43C[i];
    MATRIX *m = c->m_34;
    Cur29 *a = 0;
    Vector3 v;

    if (c->m_04 & 0x8000) {
        a = c;
    }
    if (a && a->m_5C != -1) {
        int k = a->m_5C;
        Objs29 *objs = (Objs29 *)g->m_74;
        void *o = 0;

        if (k >= 0) {
            o = objs->m_00[k];
        }
        {
            int x = m->t[0];
            int y = m->t[1];
            int z = m->t[2];

            v.vx = x;
            v.vy = y;
            v.vz = z;
        }
        VecCopyL29(&p->m_F8, &v);
        CobjetGetPosition((Cobjet *)o, &v);
        VecCopyL29(&p->m_11C, &v);
        func_80078458(p, &v);
    } else {
        p->m_00 = *m;
        p->m_00.t[0] = p->m_00.t[1] = p->m_00.t[2] = 0;
        {
            int x = m->t[0];
            int y = m->t[1];
            int z = m->t[2];

            v.vx = x;
            v.vy = y;
            v.vz = z;
        }
        VecCopyL29(&p->m_F8, &v);
        if (c->m_04 & 0x1000000) {
            func_8004FE38(&D_800CB2F0, p, c->m_220);
        }
    }
}

// A vector set, the first and last stores at the stack's offsets
static inline void SetVec29(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// An angle set from ints
static inline void SetSv29(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The player's view turned about y, then about x: a gets the first turn, out the product
static inline void View29(Ply29 *p, MATRIX *a, MATRIX *out) {
    SVECTOR ra;
    MATRIX b;
    SVECTOR rb;

    SetSv29(&ra, 0, p->m_144, 0);
    MatRotationSV_31(a, &ra.vx);
    a->t[0] = a->t[1] = a->t[2] = 0;
    SetSv29(&rb, p->m_140, 0, 0);
    MatRotationSV_31(&b, &rb.vx);
    b.t[0] = b.t[1] = b.t[2] = 0;
    MatMul(a, &b, out);
    VecRotateGte((Vector3 *)b.t, (Vector3 *)out->t);
}

// A matrix's translation as a vector
static inline Vector3 *MatTrans29(MATRIX *m) {
    return (Vector3 *)m->t;
}

// The eye: the offset turned by m and moved by t, then aimed from v
static inline void Eye29(MATRIX *m, Vector3 *off, Vector3 *t, Vector3 *v, Vector3 *e) {
    Vector3 w;

    VecRotate(m, off, &w);
    VecAdd(&w, t);
    VecAddTo(e, v, &w);
}

/* The player's view turned by the camera's two angles, its eye placed
 * from the camera's offset and the view aimed. */
void func_8004CEFC(CModuleMr3 *g, int i) {
    Ply29 *p = (Ply29 *)g->m_43C[i];
    Tab29 *t = (Tab29 *)g;
    Vector3 v;
    MATRIX out;

    p->m_140 = t->m_400[i];
    p->m_144 = t->m_408[i];
    p->m_150 = -t->m_3F8[i];
    SetVec29(&v, t->m_418[i] << 2, t->m_420[i] << 2, t->m_428[i] << 2);
    {
        MATRIX a;

        View29(p, &a, &out);
        VecAdd(MatTrans29(&out), MatTrans29(&a));
    }
    {
        Vector3 e;
        Vector3 *pe = &e;

        Eye29(&out, (Vector3 *)p->m_148, MatTrans29(&out), &v, pe);
        VecCopyL29(&p->m_F8, &e);
    }
    func_80078458(p, &v);
}

// What HudListAddText returns
struct Txt29 {
    u8 m_00[0x3C];
    int m_3C;
};
extern "C" {
extern void *gHud;
extern char D_800C66D8[];
Txt29 *HudListAddText(void *c, int a, char *s, int d, int e, int f, int g);
void func_8004D068(CModuleMr3 *g, int i);
}

// The bodies the players follow
static inline Body29 **Bodies29(CModuleMr3 *g) {
    return (Body29 **)g->m_474;
}

// in turned about y by the player's first angle into o1, then about x by
// the second into out, the translations carried along
static inline void Turn2_29(Ply29 *p, MATRIX *in, MATRIX *o1, MATRIX *out) {
    MATRIX r1;
    SVECTOR s1;
    MATRIX r2;
    SVECTOR s2;

    SetSv29(&s1, 0, p->m_144, 0);
    MatRotationSV_31(&r1, &s1.vx);
    r1.t[0] = r1.t[1] = r1.t[2] = 0;
    MatMul(in, &r1, o1);
    VecRotateGte((Vector3 *)r1.t, (Vector3 *)o1->t);
    VecAdd(MatTrans29(o1), MatTrans29(in));
    SetSv29(&s2, p->m_140, 0, 0);
    MatRotationSV_31(&r2, &s2.vx);
    r2.t[0] = r2.t[1] = r2.t[2] = 0;
    MatMul(o1, &r2, out);
    VecRotateGte((Vector3 *)r2.t, (Vector3 *)out->t);
    VecAdd(MatTrans29(out), MatTrans29(o1));
}

// v turned by m and moved by t
static inline void Apply29(MATRIX *m, Vector3 *v, Vector3 *t, Vector3 *out) {
    VecRotate(m, v, out);
    VecAdd(out, t);
}

/* The player's view from the body they follow: its matrix turned by the
 * camera's two angles, the eye from the camera's offset, aimed at the
 * body raised by the view's height; with no body, a text box. */
void func_8004D068(CModuleMr3 *g, int i) {
    // The index shifted first, then added to the array's address: written g->m_474 + i,
    // GCC adds 0x474 to the shifted index.
    int k = i << 2;
    u8 *b0 = (u8 *)g->m_474;
    Body29 **pb = (Body29 **)(b0 + k);

    if (*pb) {
        Tab29 *t = (Tab29 *)g;
        Ply29 *p;
        MATRIX r;

        {
            MATRIX m;

            MatRotationYV(&m, (*pb)->m_34);
            r = m;
        }
        p = (Ply29 *)g->m_43C[i];
        p->m_140 = t->m_400[i];
        p->m_144 = t->m_408[i];
        p->m_150 = -t->m_3F8[i];
        {
            MATRIX o2;

            {
                MATRIX o1;

                Turn2_29(p, &r, &o1, &o2);
            }
            {
                Vector3 y, x, w, h;
                Vector3 *px;

                {
                    MATRIX *mm = (*pb)->m_34;
                    int a = mm->t[0];
                    int b = mm->t[1];
                    int c = mm->t[2];

                    px = &x;
                    SetVec29(&x, a, b, c);
                    SetVec29(&y, a, b, c);
                }
                Apply29(&o2, (Vector3 *)p->m_148, MatTrans29(&o2), &w);
                VecAddTo(px, &w, &y);
                VecCopyL29(&p->m_F8, &x);
                SetVec29(&h, 0, p->m_190, 0);
                VecAddTo(&w, &y, &h);
                VecCopyL29(&x, &w);
                VecCopyL29(&p->m_11C, &w);
                func_80078458(p, px);
            }
        }
    } else {
        Txt29 *b = HudListAddText(gHud, g->m_C4[i], D_800C66D8, 0x800000, 0x800000, 0xFFFF, 0);

        if (b) {
            b->m_3C = 0x110;
        }
    }
}

// The racer's bike, or 0
static inline RaceEntry *Bike29At(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

// A rotation about y (its angle in a local of its own, so the call's
// argument is computed straight into $a1)
static inline void Rot29(MATRIX *r, int y) {
    SVECTOR a;

    a.vx = 0;
    a.vy = y;
    a.vz = 0;
    MatRotationSV_31(r, &a.vx);
}

// The matrix turned by half a turn about y into out (through
// MatRotationSV_31, r the turn), its translation added to t
static inline void Turn29(MATRIX *m, long *t, MATRIX *out, MATRIX *r) {
    Rot29(r, 0x800);
    r->t[0] = r->t[1] = r->t[2] = 0;
    MatMul(m, r, out);
    VecRotateGte((Vector3 *)r->t, (Vector3 *)out->t);
    VecAdd((Vector3 *)out->t, (Vector3 *)t);
}

void func_8004D300(CModuleMr3 *g, int i) {
    int k = g->m_470[i];
    Body29 *m = 0;
    RaceEntry *b = Bike29At(g->m_race, (s8)g->m_race->m_1E24[k]);

    if (b && (b->m_flags & 0x7E) == 0x42) {
        m = (Body29 *)b->m_bike;
    }
    if (m) {
        long unused[8];
        MATRIX *mm = m->m_34;
        int cs, sn;

        sn = mm->m[0][2];
        cs = mm->m[2][2];
        Ply29 *p = (Ply29 *)g->m_43C[i];
        int l = MathSqrt(sn * sn + cs * cs);

        if (l) {
            l = 0x1000000 / l;
        }
        sn = sn * l >> 12;
        cs = cs * l >> 12;
        p->m_00.m[1][0] = 0;
        p->m_00.m[0][1] = 0;
        p->m_00.m[1][1] = 0x1000;
        p->m_00.m[2][1] = 0;
        p->m_00.m[1][2] = 0;
        p->m_00.m[2][0] = -sn;
        p->m_00.m[0][2] = sn;
        p->m_00.m[0][0] = cs;
        p->m_00.m[2][2] = cs;
        {
            MATRIX out;
            MATRIX r;

            Turn29(&p->m_00, p->m_00.t, &out, &r);
            p->m_00 = out;
        }
        VecCopyL29(&p->m_F8, (Vector3 *)((u8 *)m + 0x64));
        p->m_00.t[0] = p->m_00.t[1] = p->m_00.t[2] = 0;
        {
            Vector3 w, v;

            SetVec29(&v, 0, 0x2000, 0);
            VecRotate(&p->m_00, &v, &w);
            VecAdd(&w, (Vector3 *)p->m_00.t);
            VecAdd(&p->m_F8, &w);
        }
        MatInvert(&p->m_00);
    }
}

/* The file's vtables, its last data (0x800C6488): two of the texts' (their
 * functions chunk_28's, then this chunk's), the class table's texts' and HUD
 * objects' (chunk_28 makes them) and the base of Cobjet2dVFonts'. chunk_28's
 * classes' vtables end this file: 28 and 29 are one file. */
extern "C" {
void func_80049C14();
void func_8004A774();
void func_8004AACC();
void func_8004AB0C();
// clang-format off
VtEntry D_800C6488_def[5] __asm__("D_800C6488") = {
    VT_NONE, VT_FUNC(func_80049C14), VT_FUNC(func_8004A774), VT_FUNC(func_8004AACC), VT_FUNC(func_8004AB0C),
};
VtEntry D_800C64B0_def[5] __asm__("D_800C64B0") = {
    VT_NONE, VT_FUNC(func_8004C0FC), VT_FUNC(func_8004C0F4), VT_FUNC(func_8004C0EC), VT_FUNC(func_8004C0E4),
};
VtEntry gCobjetVFontsVtable_def[2] __asm__("_vt.12CobjetVFonts") = {VT_NONE, VT_FUNC(CobjetVFontsDelete)};
VtEntry gCobjetHudVtable_def[2] __asm__("_vt.9CobjetHud") = {VT_NONE, VT_FUNC(CobjetHudDelete)};
VtEntry gCobjet2dVFontsVtable_def[2] __asm__("_vt.14Cobjet2dVFonts") = {VT_NONE, VT_FUNC(Cobjet2dVFontsDelete)};
VtEntry D_800C6508_def[2] __asm__("D_800C6508") = {VT_NONE, VT_FUNC(func_8004C184)};
// clang-format on
}

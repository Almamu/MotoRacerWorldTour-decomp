#include "common.h"
#include "mulshift.h"
#include "psyq.h"
#include "gte.h"
#include "langimg/vecmath.h"

void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* Lists, a table of entries, and their counts (docs/matching/issue-48-langimg-chunk47.md) */

extern "C" {
// A 20-byte element of a list's array
struct Elem47 {
    u8 m_00[0x14];
};
struct List47 {
    int m_00;
    int m_04;
    int m_08; // the count
    Elem47 *m_0C;
};
// A singly linked node and its key
// What func_80070E20 searches: a list's head at 0x60
struct Owner47 {
    u8 m_00[0x60];
    struct Node47 *m_60;
    int m_64;
};
struct Node47 {
    Node47 *m_00;
    int m_04;
};
// Five positions, the newest last, and the differences between them
struct Hist47 {
    Vector3 m_00;
    Vector3 m_0C;
    Vector3 m_18;
    Vector3 m_24;
    Vector3 m_30;
};
// A replay frame: a value, a position and an angle
struct Frame47 {
    int m_00;
    Vector3 m_04;
    SVECTOR m_10;
};
// A replay's recorder: its bit stream, and the positions' and angles'
// histories
struct Obj47 {
    int m_00;      // frames written
    int m_04;      // frames read
    u8 m_08[0x28]; // the bit stream
    int m_30;      // ticks to the next frame
    Hist47 m_34;
    Hist47 m_70;
    Frame47 m_AC; // the last frame read
    Frame47 m_C4; // the frame read
    int m_DC;
    int m_E0;
    int m_E4;
    int m_E8;
    int m_EC;
    int m_F0;
    int m_F4[8];
    int m_114;
};
// The 124-byte entries at D_800CB5E0
struct Ent47 {
    u8 m_00[0xC];
    void *m_0C; // the first part's vtable
    u8 m_10[0x30];
    u8 m_40[0xC]; // the second part
    void *m_4C;   // its vtable
    u8 m_50[0x20];
    u8 m_70; // last frame's flags at the model's 0x158
    u8 m_71[7];
    int m_78; // the voice playing, or -1
};

// A position, an angle (12 bits) and a length
struct Ang47 {
    int m_00;
    int m_04;
    u16 m_08;
    short m_0A;
};
struct Pos47 {
    int m_00;
    int m_04;
    int m_08;
};
struct SinCos47 {
    short m_00;
    short m_02;
};
struct Cam47 {
    u8 m_00[8];
    Vector3 m_08;
    Vector3 m_14;
    u8 m_20[0x1C];
};
// What D_800D11D0 holds, as far as it's used here
struct World47 {
    u8 m_00[3];
    s8 m_03;
    u8 m_04[0x1C08];
    Cam47 m_1C0C[3];
    u8 m_1CC0[0x10];
    Cam47 *m_1CD0;
    Vector3 *m_1CD4; // the listener's position
    Vector3 *m_1CD8; // and the point it faces
    u8 m_1CDC[0x1A];
    short m_1CF6;
    int m_1CF8;
    int m_1CFC;
};
// A bike's model, as its sounds read it
struct Mdl47 {
    u8 m_00[0x59];
    s8 m_59; // the player's
    u8 m_5A[2];
    u8 m_5C; // a bump's strength; bit 7: a hard one
    u8 m_5D;
    u8 m_5E;
    u8 m_5F[5];
    Vector3 m_64;
    u8 m_70[0x14];
    Vector3 m_84;
    u8 m_90[0x98];
    int m_128;
    u8 m_12C[0x2C];
    s8 m_158;
};
struct Mode47 {
    u8 m_00[0x3EC];
    int m_3EC; // the game mode
};
// A bike, as its sounds read it
struct Bk47 {
    u8 m_00[0x2C];
    Mode47 *m_2C;
    Mdl47 *m_30;
    u8 m_34[0x10];
    s8 m_44;
    u8 m_45[0x143];
    s8 m_188;
    s8 m_189;
    u8 m_18A[0xD2];
    int m_25C;
    u8 m_260[4];
    Vector3 m_264;
    u8 m_270[4];
    int m_274;
    Vector3 m_278;
    u8 m_284[0x7C];
    u8 m_300;
    u8 m_301;
    u8 m_302;
    u8 m_303;
    u8 m_304[0x1C];
    u32 m_320;
    s8 m_324;
};
extern SinCos47 gSinCosTable[];
extern int D_800C838C;
extern short D_800D2EC4[];
extern s8 D_800C7F2D;
extern s8 D_800C8388;
extern int D_800C83C0;
extern short D_800C7F18;
extern int D_800CB5E0; // the five entries (built with la)
#define ENTS47 ((Ent47 *)&D_800CB5E0)
extern World47 D_800D11D0;
extern int D_800CB5D8;
int func_80096900(void *p);
void func_80096918(void *p, int a);
void func_8006F7D4(void);
void func_800145A8(void *p);
void func_8006DF90(void);
void func_8001480C(void *p);
void func_8006F1E0(Ent47 *e);
void func_8006F270(Ent47 *e);
void func_8006FE64(Obj47 *o, int a);
int func_80096884(void *c);
void func_8009682C(void *c);
void func_8009674C(void *c, int a, int b, int d, int e, int f);
void func_800966DC(void *c);
void func_8006FA30(int a, int b);
void func_8006DFB4(void);
void func_80013450(Cam47 *c, int a, int b, int d, int e);
void func_80015730(void);
void func_80015764(void);
void func_800121C0(int a);
void __builtin_delete(void *p);

void func_8006F7D4(void);
void func_8006F968(int i, int a, int b, int d, int e);
void func_8006F9BC(int mode);
short func_8006FAF8(int a, int b);
Obj47 *func_8006FC70(Obj47 *o);
void func_8006FCAC(Obj47 *o, int flags);
void func_8006FCF8(Obj47 *o);
void func_8006FD40(Obj47 *o);
void func_8006FF0C(Obj47 *o);
int func_80070CCC(Ang47 *a, Pos47 *p);
void func_80070D54(Ang47 *a, int *out);
void func_8006FE64(Obj47 *o, int a);
void func_8006FA30(int ch, int vol);
Obj47 *func_8006FDAC(Obj47 *o, Obj47 *src);
void func_80070C10(Ang47 *a, Pos47 *f, Pos47 *b);
void func_8006F88C(int i, u8 *x, int d);
void func_80096C14(void *d, void *s);
void func_800153FC(int v);
void func_80012120(void *c, int v);
void func_8006F21C(Ent47 *e);
void func_80070A40(Hist47 *h, Vector3 *v);
// The bit stream at an object's 0x08: a bit written or read, then a value
// in one of the widths listed (the list ends 0x20, -1)
void func_80096ACC(void *s, int n, int bit);
void func_80096CA8(void *s, int v, ...);
int func_80096B74(void *s, int n);
int func_80096D84(void *s, ...);
void func_8006FF78(Obj47 *o, Frame47 *f);
void func_80070140(Obj47 *o, Frame47 *f);
void func_80070314(Obj47 *o, int dt, Vector3 pos, SVECTOR ang);
int func_8007057C(Obj47 *o, int dt, Vector3 *pos, SVECTOR *ang);
void func_80070B2C(Hist47 *h, Vector3 *v);
void func_8006FB74(void);
void func_80013CFC(World47 *w);
void func_8006E054(void *p);
extern int D_800CB5DC;
extern int D_800C83D8; // the entries' two vtables (built with la)
extern int D_800C8400;
void func_8006F29C(Ent47 *e, Bk47 *b);
extern s8 D_800C7F2C;
extern s8 D_800C7F2E;
void func_8001483C(World47 *w, int k, int n);
int func_80063A30(Mdl47 *m);
void func_8006E474(void *s, Bk47 *b);
void func_8006EB54(Ent47 *e, Bk47 *b);
int func_8006CB68(int vol, int a, int b, int c, int d, int e);
int func_80014A98(World47 *w, int a, int mode);
void func_80014368(World47 *w, int v, int vol);
void func_80014B18(World47 *w, int v);
void func_80014530(World47 *w, Vector3 *a, Vector3 *b);
void func_80014B74(World47 *w, int v);

void func_8006F7A0(void);
void func_8006F824(int i);
void func_8006F858(int i, void *x);
short func_8006FADC(int i);
void func_8006FB3C(void);
int func_8006FD78(Obj47 *o);
int func_8006FD98(int *q);
void func_8006FE5C(int *p);
void func_8006FF44(Obj47 *o);
Elem47 *func_80070D98(List47 *l, int i);
Elem47 *func_80070DB0(List47 *l);
Elem47 *func_80070DD0(List47 *l);
int func_80070DF4(Owner47 *o, int key, Node47 *n);
int func_80070E20(Owner47 *o, int key);
int func_80070E40(List47 *l, int pt, Pos47 *p, int *dist, int step, int f, Elem47 *end, int hi,
                  int lo);
int func_80071BCC(Pos47 p, Elem47 *a, Elem47 *b);
}

// The sine and cosine tables' lookups (a 12-bit angle)
static inline short Sin47(int a) {
    return gSinCosTable[a & 0xFFF].m_02;
}

static inline short Cos47(int a) {
    return gSinCosTable[a & 0xFFF].m_00;
}

static inline void VecZero(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void SVecZero(SVECTOR *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// A vector's words as a short vector, all read before the stores
static inline void SVecFromL47(SVECTOR *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecCopy(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

// A bump's strength (0x80: a hard one) as a volume
static inline int Bump47(u8 h) {
    int v = h << 1;

    if (v >= 0) {
        if (v < 0x100) {
            return v;
        }
        return 0xFF;
    }
    return 0;
}

// A one-shot sound started at full volume
static inline void Play47(World47 *w, int id) {
    int n = func_80014A98(w, id, 0);

    func_80014368(w, n, 0x7F);
    func_80014B18(w, n);
}

/* A bike's sounds each frame: the listener, the engine, the bumps, the
 * skids and the wind. */
void func_8006F29C(Ent47 *e, Bk47 *b) {
    World47 *w = &D_800D11D0;
    Mdl47 *m;
    int k;

    w->m_1CF8 = 0x24E6;
    if (b->m_320 & 0xFF00FF) {
        Cam47 *cam = w->m_1CD0;

        w->m_1CF6 = 0x1000;
        w->m_1CD4 = &cam->m_08;
        w->m_1CD8 = &cam->m_14;
    } else {
        Mdl47 *p = b->m_30;

        w->m_1CF6 = 0xCCC;
        w->m_1CD4 = &p->m_64;
        w->m_1CD8 = &p->m_84;
    }
    k = b->m_44;
    D_800D11D0.m_1CFC = k;
    func_8001483C(&D_800D11D0, k, 0x20);
    if ((u32)(b->m_2C->m_3EC - 5) < 2) {
        int hard = (func_80063A30(b->m_30) & 7) >= 6;

        if (hard) {
            D_800D11D0.m_03 = 1;
        }
        func_8006E474(e->m_40, b);
    } else {
        if (D_800C7F2E) {
            D_800D11D0.m_03 = 1;
        }
        func_8006EB54(e, b);
    }
    m = b->m_30;
    if (m->m_59) {
        s8 f = m->m_158;

        if (!(e->m_70 & 1) && (f & 1)) {
            int sp = -m->m_128;
            int v;

            if (sp > 0x1000) {
                if (sp < 0x2000) {
                    v = (sp - 0x1000) * 255 / 4096;
                } else {
                    v = 255;
                }
            } else {
                v = 0;
            }
            if (v) {
                func_8006CB68(v, 0x58, 0x59, 0x5A, -1, -1);
            }
        }
        e->m_70 = f;
    }
    if (b->m_324) {
        if (D_800C7F2C) {
            Play47(&D_800D11D0, 0x67);
        }
        b->m_324 = 0;
    }
    if (b->m_188) {
        Play47(&D_800D11D0, 0x57);
    }
    if (m->m_5C) {
        int h = m->m_5C;
        int g = Bump47(h);

        if ((s8)m->m_5C < 0) {
            func_8006CB68(g, 0x5E, -1, -1, -1, -1);
        }
        func_8006CB68(g, 0x5C, 0x5D, -1, -1, -1);
        m->m_5C = 0;
    }
    if (m->m_5D) {
        func_8006CB68(m->m_5D, 0x5C, 0x5D, -1, -1, -1);
        m->m_5D = 0;
    }
    if (m->m_5E) {
        m->m_5E = 0;
    }
    D_800D11D0.m_1CF8 = 0x48E;
    func_80014530(&D_800D11D0, &b->m_278, &b->m_264);
    if (b->m_189) {
        if (b->m_301) {
            int d = b->m_25C >> 6;
            int v;

            d = (d ^ (b->m_25C >> 31)) - (b->m_25C >> 31);
            if (d > 0x60) {
                if (d < 0x380) {
                    v = (d - 0x60) * 255 / 800;
                } else {
                    v = 255;
                }
            } else {
                v = 0;
            }
            if (b->m_300 < 4) {
                func_8006CB68(v, 0x6D, -1, -1, -1, -1);
            }
        }
        if (b->m_303 >= 3) {
            int cur = e->m_78;
            int s, vol;

            if (cur == -1) {
                int n = func_80014A98(&D_800D11D0, 0x6E, 0);

                func_80014368(&D_800D11D0, n, 0x7F);
                func_80014B18(&D_800D11D0, n);
                e->m_78 = n;
                if (n == cur) {
                    goto done;
                }
            }
            s = b->m_274;
            if (s > 0x666) {
                if (s < 0x1999) {
                    vol = (s - 0x666) * 127 / 0x1333;
                } else {
                    vol = 0x7F;
                }
            } else {
                vol = 0;
            }
            func_80014368(&D_800D11D0, e->m_78, vol);
        } else if (e->m_78 != -1) {
            func_80014B74(&D_800D11D0, e->m_78);
            e->m_78 = -1;
        }
    } else if (e->m_78 != -1) {
        func_80014B74(&D_800D11D0, e->m_78);
        e->m_78 = -1;
    }
done:
    D_800D11D0.m_1CF8 = 0;
    D_800D11D0.m_1CF6 = 0x1000;
    D_800D11D0.m_03 = 0;
}

void func_8006F7A0(void) {
    func_8006F7D4();
    func_800145A8(&D_800D11D0);
    func_8006DF90();
}

void func_8006F7D4(void) {
    u32 i;

    for (i = 0; i < 5; i++) {
        func_8006F270(ENTS47 + i);
    }
    func_8006DFB4();
}

void func_8006F824(int i) {
    func_8006F1E0(&ENTS47[i]);
}

void func_8006F858(int i, void *x) {
    // x goes on in $a1 untouched
    ((void (*)(Ent47 *, void *))func_8006F270)(&ENTS47[i], x);
}

void func_8006F88C(int i, u8 *x, int d) {
    int v = 0x40;

    if (D_800C7F2D) {
        v = *(int *)((i << 2) + (u8 *)&D_800C838C);
    }
    D_800D2EC4[0] = v;
    if (((s8 *)x)[0x185]) {
        func_8006F858(i, x);
    }
    if (d <= 0x95FFF && !D_800C8388) {
        func_8006F29C(&ENTS47[i], (Bk47 *)x);
    } else {
        func_8006F21C(&ENTS47[i]);
    }
}

void func_8006F968(int i, int a, int b, int d, int e) {
    World47 *w = &D_800D11D0;
    Cam47 *c = &w->m_1C0C[i];

    func_80013450(c, a, b, d, e);
    w->m_1CD0 = c;
}

void func_8006F9BC(int mode) {
    switch (mode) {
    case 0:
        func_80015730();
        func_800121C0(0);
        break;
    case 1:
        func_80015764();
        func_800121C0(1);
        break;
    case 2:
        func_80015764();
        func_800121C0(1);
        break;
    }
}

/* Sets one of the volumes (0 to 63): 5 the master, 6 the CD's, the others
 * a channel's. */
void func_8006FA30(int ch, int vol) {
    int v;

    if (vol >= 0) {
        if (vol < 0x40) {
            v = vol;
        } else {
            v = 0x3F;
        }
    } else {
        v = 0;
    }
    if (ch == 5) {
        SpuSetCommonMasterVolume((short)(v << 6), (short)(v << 6));
    } else if (ch == 6) {
        func_800153FC(v * 2);
    } else {
        func_80012120(*(void **)((ch << 2) + (u8 *)&D_800C83C0), v * 2);
    }
    *(short *)((ch << 1) + (u8 *)&D_800C7F18) = v;
}

short func_8006FADC(int i) {
    i <<= 1;
    return *(short *)((u8 *)&D_800C7F18 + i);
}

short func_8006FAF8(int a, int b) {
    func_8006FA30(a, func_8006FADC(a) + b);
    return func_8006FADC(a);
}

void func_8006FB3C(void) {
    if (--D_800CB5D8 == 0) {
        func_8001480C(&D_800D11D0);
    }
}

/* The static objects' construction, by their first users: D_800D11D0 (its
 * arrays' elements have empty constructors), then the five entries. */
/* The static objects' construction, by their first users: D_800D11D0 (its
 * arrays' elements have empty constructors), then the five entries. */
void func_8006FB74(void) {
    int i;
    Ent47 *e;

    if (++D_800CB5D8 == 1) {
        World47 *w = &D_800D11D0;
        int j;
        int k;

        u8 *q = (u8 *)w;

        j = 63;
        do {
            q += 4;
        } while (--j != -1);
        k = 1;
        do {
            q += 4;
        } while (--k != -1);
        func_80013CFC(w);
    }
    if (++D_800CB5DC == 1) {
        e = ENTS47;
        i = 4;
        do {
            func_8006E054(e);
            e->m_0C = &D_800C83D8;
            func_8006E054(e->m_40);
            e->m_4C = &D_800C8400;
            func_8006F1E0(e);
            e++;
        } while (--i != -1);
    }
}

Obj47 *func_8006FC70(Obj47 *o) {
    func_800966DC(o->m_08);
    func_8006FE64(o, 1);
    o->m_00 = 0;
    return o;
}

void func_8006FCAC(Obj47 *o, int flags) {
    func_8006FD40(o);
    func_8009682C(o->m_08);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

void func_8006FCF8(Obj47 *o) {
    void *c = o->m_08;

    if (!func_80096884(c)) {
        func_8009674C(c, 0x2800, 0, 0, 0, 0);
    }
}

void func_8006FD40(Obj47 *o) {
    void *c = o->m_08;

    if (func_80096884(c)) {
        func_8009682C(c);
    }
}

int func_8006FD78(Obj47 *o) {
    return func_80096900(o->m_08) < 0x1C;
}

int func_8006FD98(int *q) {
    return q[1] < q[0] - 1;
}

Obj47 *func_8006FDAC(Obj47 *o, Obj47 *src) {
    int i;

    if (func_80096884(o->m_08) && func_80096884(src->m_08)) {
        func_80096C14(o->m_08, src->m_08);
        o->m_00 = src->m_00;
        o->m_F0 = src->m_F0;
        for (i = 0; i < 8; i++) {
            o->m_F4[i] = src->m_F4[i];
        }
        func_8006FF44(o);
    }
    return o;
}

void func_8006FE5C(int *p) {
    *p = 0;
}

void func_8006FE64(Obj47 *o, int a) {
    Vector3 z;
    int i;

    o->m_30 = 0;
    o->m_04 = 0;
    o->m_E4 = 0;
    o->m_E8 = 0;
    o->m_E0 = 0;
    o->m_EC = 0;
    VecZero(&z);
    VecCopy(&o->m_34.m_30, &z);
    VecCopyL(&o->m_34.m_18, &o->m_34.m_30);
    VecZero(&z);
    VecCopy(&o->m_70.m_30, &z);
    VecCopyL(&o->m_70.m_18, &o->m_70.m_30);
    if (a) {
        o->m_F0 = -1;
        for (i = 0; i < 8; i++) {
            o->m_114 = -1;
        }
    }
}

void func_8006FF0C(Obj47 *o) {
    func_8006FE64(o, 1);
    o->m_00 = 0;
    func_80096918(o->m_08, 2);
}

void func_8006FF44(Obj47 *o) {
    func_8006FE64(o, 0);
    func_80096918(o->m_08, 1);
}

/* A frame written: each part a bit (present or not), then its values. */
void func_8006FF78(Obj47 *o, Frame47 *f) {
    void *s = o->m_08;
    int has;

    has = f->m_00 != 0;
    func_80096ACC(s, 1, has);
    if (has) {
        func_80096CA8(s, f->m_00, 4, 7, 0x20, -1);
    }
    has = (f->m_04.vx | f->m_04.vy | f->m_04.vz | f->m_10.vx | f->m_10.vy | f->m_10.vz) != 0;
    func_80096ACC(s, 1, has);
    if (has) {
        func_80096CA8(s, f->m_04.vx, 4, 7, 10, 0x20, -1);
        func_80096CA8(s, f->m_04.vy, 4, 7, 10, 0x20, -1);
        func_80096CA8(s, f->m_04.vz, 4, 7, 10, 0x20, -1);
        func_80096CA8(s, f->m_10.vx, 3, 5, 7, 9, 0x20, -1);
        func_80096CA8(s, f->m_10.vy, 3, 5, 7, 9, 0x20, -1);
        func_80096CA8(s, f->m_10.vz, 3, 5, 7, 9, 0x20, -1);
    }
    o->m_00++;
}

/* A frame read back, its absent parts zero. */
void func_80070140(Obj47 *o, Frame47 *f) {
    if (func_80096B74(o->m_08, 1)) {
        f->m_00 = func_80096D84(o->m_08, 4, 7, 0x20, -1);
    } else {
        f->m_00 = 0;
    }
    if (func_80096B74(o->m_08, 1)) {
        f->m_04.vx = func_80096D84(o->m_08, 4, 7, 10, 0x20, -1);
        f->m_04.vy = func_80096D84(o->m_08, 4, 7, 10, 0x20, -1);
        f->m_04.vz = func_80096D84(o->m_08, 4, 7, 10, 0x20, -1);
        f->m_10.vx = func_80096D84(o->m_08, 3, 5, 7, 9, 0x20, -1);
        f->m_10.vy = func_80096D84(o->m_08, 3, 5, 7, 9, 0x20, -1);
        f->m_10.vz = func_80096D84(o->m_08, 3, 5, 7, 9, 0x20, -1);
    } else {
        {
            Vector3 v;

            VecZero(&v);
            VecCopyL(&f->m_04, &v);
        }
        {
            SVECTOR sv;

            SVecZero(&sv);
            f->m_10 = sv;
        }
    }
    o->m_04++;
}

/* The replay's recorder, each tick: every third, the position (scaled) and
 * angle go through their histories and a frame of their changes is written. */
#ifdef NON_MATCHING
// 138 off, 64 aligned since group 4z's greedy sweep (a `do`, two swaps), from 68.
// 147 off: the original saves $s5 (never used: its frame is 8 bytes larger) and the registers
// follow; the block moves' temporaries start a register later ($t5). The angle's copy reads the
// history's three words through an inline (lw from &o->m_70, the first folded) as the original.
void func_80070314(Obj47 *o, int dt, Vector3 pos, SVECTOR ang) {
    Frame47 f;
    Vector3 p;
    SVECTOR a;
    int e;
    int old;

    if (!func_80096884(o->m_08) || func_8006FD78(o)) {
        return;
    }
    o->m_E8 += dt;
    if (o->m_30 == 0) {
        p = pos;
        a = ang;
        VecMulFix(&p, 0x32);
        a.vx >>= 4;
        a.vy >>= 4;
        a.vz >>= 4;
        VecCopyL(&o->m_34.m_24, &o->m_34.m_30);
        VecCopyL(&o->m_34.m_0C, &o->m_34.m_18);
        VecCopyL(&o->m_34.m_30, &p);
        {
            Vector3 t;

            VecSubToV(&t, &o->m_34.m_30, &o->m_34.m_24);
            VecCopyL(&o->m_34.m_18, &t);
            VecSubToV(&t, &o->m_34.m_18, &o->m_34.m_0C);
            VecCopyL(&o->m_34.m_00, &t);
        }
        {
            Vector3 t;

            t.vy = a.vy;
            t.vx = a.vx;
            t.vz = a.vz;
            func_80070B2C(&o->m_70, &t);
        }
        VecCopyL(&f.m_04, &o->m_34.m_00);
        {
            SVECTOR sv;

            SVecFromL47(&sv, &o->m_70.m_00);
            f.m_10 = sv;
        }
        do {
            e = o->m_E8 - o->m_E4;
        } while (0);
        old = o->m_E0;
        o->m_E0 = e;
        f.m_00 = e - old;
        o->m_E4 = o->m_E8;
        o->m_DC = old;
        func_8006FF78(o, &f);
        o->m_30 = 3;
    }
    o->m_30--;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_47", func_80070314);
#endif

// The last frame read made the one before
static inline void Prev47(Obj47 *o, Vector3 *pv, Vector3 *cv) {
    o->m_AC.m_00 = o->m_C4.m_00;
    VecCopyL(pv, cv);
    o->m_AC.m_10 = o->m_C4.m_10;
}

// func_80070A40 (a history pushed, the sums from the newest change)
static inline void Push47(Hist47 *h, Vector3 *v) {
    Vector3 t;

    VecCopyL(&h->m_24, &h->m_30);
    VecCopyL(&h->m_0C, &h->m_18);
    VecCopyL(&h->m_00, v);
    VecAddToV(&t, &h->m_00, &h->m_0C);
    VecCopyL(&h->m_18, &t);
    VecAddToV(&t, &h->m_18, &h->m_24);
    VecCopyL(&h->m_30, &t);
}

// The angle pushed through its history as a long vector
static inline void PushA47(Hist47 *h, SVECTOR *a) {
    Vector3 t;

    t.vx = a->vx;
    t.vy = a->vy;
    t.vz = a->vz;
    func_80070A40(h, &t);
}

// The angle history's newest as the angle
static inline void GetA47(SVECTOR *a, Hist47 *h) {
    int x = h->m_30.vx;
    int y = h->m_30.vy;
    int z = h->m_30.vz;
    SVECTOR sv;

    sv.vx = x;
    sv.vy = y;
    sv.vz = z;
    *a = sv;
}

// The angle back to its scale
static inline void Shl47(SVECTOR *a) {
    int x = a->vx;
    int y = a->vy;
    int z = a->vz;

    a->vx = x << 4;
    a->vy = y << 4;
    a->vz = z << 4;
}

// IR plus IR0 times the vector in MAC (gpl 1)
#define GTE_GPL47() __asm__ volatile("nop\n\tnop\n\t.word 0x4BA8003E")

// The frames' position and angle go to the inlines as their own addresses (&o->m_C4.m_04, not a
// pointer set before the loop): the loop hoists the addresses into saved registers, and CSE reads
// each first word through the object (0xC8($s3)), as the original. The pointers for the
// interpolation are set after the loop, the position's words read into locals first. The angle
// words go through ints, which keeps the original's lw and lh.
/* The replay player, each tick: frames read up to the time reached, the
 * position and angle interpolated between the last two. */
int func_8007057C(Obj47 *o, int dt, Vector3 *pos, SVECTOR *ang) {
    int r = 0;
    Vector3 *pv, *cv;
    SVECTOR *ca;

    if (func_80096884(o->m_08) && !func_8006FD78(o)) {
        o->m_EC += dt;
        while (o->m_E8 < o->m_EC && !func_8006FD78(o)) {
            int d, e;

            Prev47(o, &o->m_AC.m_04, &o->m_C4.m_04);
            func_80070140(o, &o->m_C4);
            Push47(&o->m_34, &o->m_C4.m_04);
            PushA47(&o->m_70, &o->m_C4.m_10);
            VecCopyL(&o->m_C4.m_04, &o->m_34.m_30);
            GetA47(&o->m_C4.m_10, &o->m_70);
            VecMulFix(&o->m_C4.m_04, 0x51EB8);
            Shl47(&o->m_C4.m_10);
            if (o->m_04 == 1) {
                Prev47(o, &o->m_AC.m_04, &o->m_C4.m_04);
            }
            d = o->m_E0;
            e = o->m_C4.m_00 + d;
            o->m_DC = d;
            o->m_E0 = e;
            o->m_E4 = o->m_E8;
            o->m_E8 += e;
        }
        pv = &o->m_AC.m_04;
        cv = &o->m_C4.m_04;
        ca = &o->m_C4.m_10;
        {
            int k = ((o->m_EC - o->m_E4) << 12) / (o->m_E8 - o->m_E4);
            int x, y, z;
            int px, py, pz;
            SVECTOR *pa;

            {
                int ax = pv->vx;
                int ay = pv->vy;
                int az = pv->vz;
                int bx = cv->vx;
                int by = cv->vy;
                int bz = cv->vz;

                pos->vx = ax + MULSHIFT(bx - ax, k, 12);
                pos->vy = ay + MULSHIFT(by - ay, k, 12);
                pos->vz = az + MULSHIFT(bz - az, k, 12);
            }
            x = ca->vx;
            y = ca->vy;
            z = ca->vz;
            pa = &o->m_AC.m_10;
            px = pa->vx;
            py = pa->vy;
            pz = pa->vz;
            GTE_MTC2(px, 25);
            GTE_MTC2(py, 26);
            GTE_MTC2(pz, 27);
            GTE_MTC2(k, 8);
            x -= px;
            y -= py;
            z -= pz;
            while (x > 0x800) {
                x -= 0x1000;
            }
            while (y > 0x800) {
                y -= 0x1000;
            }
            while (z > 0x800) {
                z -= 0x1000;
            }
            while (x < -0x800) {
                x += 0x1000;
            }
            while (y < -0x800) {
                y += 0x1000;
            }
            while (z < -0x800) {
                z += 0x1000;
            }
            GTE_MTC2(x, 9);
            GTE_MTC2(y, 10);
            GTE_MTC2(z, 11);
            GTE_GPL47();
            GTE_MFC2(x, 9);
            GTE_MFC2(y, 10);
            GTE_MFC2(z, 11);
            r = 1;
            ang->vx = x;
            ang->vy = y;
            ang->vz = z;
        }
    }
    return r;
}

void func_80070A40(Hist47 *h, Vector3 *v) {
    Vector3 t;

    VecCopyL(&h->m_24, &h->m_30);
    VecCopyL(&h->m_0C, &h->m_18);
    VecCopyL(&h->m_00, v);
    VecAddToV(&t, &h->m_00, &h->m_0C);
    VecCopyL(&h->m_18, &t);
    VecAddToV(&t, &h->m_18, &h->m_24);
    VecCopyL(&h->m_30, &t);
}

void func_80070B2C(Hist47 *h, Vector3 *v) {
    Vector3 t;

    VecCopyL(&h->m_24, &h->m_30);
    VecCopyL(&h->m_0C, &h->m_18);
    VecCopyL(&h->m_30, v);
    VecSubToV(&t, &h->m_30, &h->m_24);
    VecCopyL(&h->m_18, &t);
    VecSubToV(&t, &h->m_18, &h->m_0C);
    VecCopyL(&h->m_00, &t);
}

/* The points ahead of and behind a, at its length along its angle. */
void func_80070C10(Ang47 *a, Pos47 *f, Pos47 *b) {
    Vector3 v;
    int s = Sin47(a->m_08 + 0x400);
    int c = Cos47(a->m_08 + 0x400);

    v.vx = (s * a->m_0A) >> 6;
    v.vy = 0;
    v.vz = (c * a->m_0A) >> 6;
    if (f) {
        f->m_00 = a->m_00 + v.vx;
        f->m_04 = 0;
        f->m_08 = a->m_04 + v.vz;
    }
    if (b) {
        b->m_00 = a->m_00 - v.vx;
        b->m_04 = 0;
        b->m_08 = a->m_04 - v.vz;
    }
}

/* How far p is ahead of a, along a's angle (4.12). */
int func_80070CCC(Ang47 *a, Pos47 *p) {
    int dx = p->m_00 - a->m_00;
    int dz = p->m_08 - a->m_04;
    int s = gSinCosTable[a->m_08 & 0xFFF].m_02;
    int c = gSinCosTable[a->m_08 & 0xFFF].m_00;

    return MULSHIFT(dx, s, 12) + MULSHIFT(dz, c, 12);
}

/* The angle's sine and cosine, and 0 between. */
void func_80070D54(Ang47 *a, int *out) {
    out[0] = gSinCosTable[a->m_08 & 0xFFF].m_02;
    out[1] = 0;
    out[2] = gSinCosTable[a->m_08 & 0xFFF].m_00;
}

Elem47 *func_80070D98(List47 *l, int i) {
    return &l->m_0C[i];
}

Elem47 *func_80070DB0(List47 *l) {
    return func_80070D98(l, 0);
}

Elem47 *func_80070DD0(List47 *l) {
    return func_80070D98(l, l->m_08 - 1);
}

/* Whether key is in the list from n. */
/* Whether key is in the list from n. */
int func_80070DF4(Owner47 *o, int key, Node47 *n) {
    int found = 0;

next:
    if (n) {
        found = n->m_04 == key;
        n = n->m_00;
        if (!found) {
            goto next;
        }
    }
    return found;
}

int func_80070E20(Owner47 *o, int key) {
    return func_80070DF4(o, key, (Node47 *)&o->m_60);
}

/* A walk from point pt of list l to the point p is level with: *dist its distance from the
 * point reached, step the direction (back when negative), f whether func_80071BCC must agree,
 * end the point before pt, lo a point not to pass (then -1). */
#ifdef NON_MATCHING
// Written in the original's block order with gotos, the first walk back as a loop (its -1 kept
// in a saved register by -fmove-all-movables), the others' -1 in a variable of its own (m) that
// shares pt's register. Registers only: pt and lo swapped between $s3 and $s7 (19 off).
int func_80070E40(List47 *l, int pt, Pos47 *p, int *dist, int step, int f, Elem47 *end, int hi,
                  int lo) {
    int r = -1;
    int m;
    int done = 0;
    int i, j, d;
    Elem47 *cur, *prev;

    if (pt == -1) {
        goto out;
    }
    cur = func_80070D98(l, pt);
    if (!cur) {
        goto out;
    }
    *dist = func_80070CCC((Ang47 *)cur, p);
    if (f) {
        int ok = (*dist < 0 && step > 0 && func_80071BCC(*p, end, cur)) ||
                 (*dist >= 0 && step < 0 && func_80071BCC(*p, cur, end));

        if (ok) {
            goto found;
        }
    }
    if (*dist >= 0) {
        goto ahead;
    }
    if (step > 0) {
        goto fwd;
    }
    if (pt == 0) {
        goto first;
    }
    /* Back, from behind: the first point p is ahead of */
    j = pt - 1;
    if (done) {
        goto fail;
    }
    if (r != -1) {
        goto out;
    }
    for (;;) {
        if (j < 0) {
            goto out;
        }
        if (j == lo) {
            done = 1;
        } else {
            int e;

            prev = cur;
            cur = func_80070D98(l, j);
            *dist = e = func_80070CCC((Ang47 *)cur, p);
            if (e >= 0 && (!f || func_80071BCC(*p, cur, prev))) {
                r = j;
            }
        }
        j--;
        if (done) {
            goto fail;
        }
        if (r != -1) {
            goto out;
        }
    }

fwd:
    d = *dist;
    if (pt == l->m_08 - 1) {
    none:
        r = -1;
        goto out;
    }
    i = pt + 1;
    if (done) {
        goto b_end;
    }
    if (d >= 0) {
        goto b_found;
    }
b_top:
    if (i >= l->m_08) {
        goto b_end;
    }
    if (i == lo) {
        done = 1;
        goto b_next;
    }
    cur = func_80070D98(l, i);
    d = func_80070CCC((Ang47 *)cur, p);
b_next:
    i++;
    if (done) {
        goto b_end;
    }
    if (d < 0) {
        goto b_top;
    }
b_end:
    if (d < 0) {
        goto none;
    }
b_found:
    if (i == l->m_08 - 1) {
        r = pt;
        *dist = d;
        goto out;
    }
    if (done) {
        goto fail;
    }
    if (r != -1) {
        goto out;
    }
    m = -1;
c_top:
    if (i >= l->m_08) {
        goto out;
    }
    prev = cur;
    if (i == lo) {
        done = 1;
        goto c_next;
    }
    cur = func_80070D98(l, i);
    d = func_80070CCC((Ang47 *)cur, p);
    if (d >= 0) {
        if (i == l->m_08 - 1) {
            *dist = d;
            r = l->m_08 - 1;
            goto c_next;
        }
    } else if (!f || func_80071BCC(*p, prev, cur)) {
        r = i - 1;
        goto c_next;
    }
    *dist = d;
c_next:
    i++;
    if (done) {
        goto fail;
    }
    if (r != m) {
        goto out;
    }
    goto c_top;

ahead:
    if (step < 0) {
        goto back;
    }
    if (pt == l->m_08 - 1) {
    found:
        r = pt;
        goto out;
    }
    i = pt + 1;
    if (done) {
        goto fail;
    }
    if (r != -1) {
        goto out;
    }
    m = -1;
d_top:
    if (i >= l->m_08) {
        goto out;
    }
    prev = cur;
    if (i == lo) {
        done = 1;
        goto d_next;
    }
    cur = func_80070D98(l, i);
    d = func_80070CCC((Ang47 *)cur, p);
    if (d >= 0) {
        if (i == l->m_08 - 1) {
            *dist = d;
            r = l->m_08 - 1;
            goto d_next;
        }
    } else if (!f || func_80071BCC(*p, prev, cur)) {
        r = i - 1;
        goto d_next;
    }
    *dist = d;
d_next:
    i++;
    if (done) {
        goto fail;
    }
    if (r != m) {
        goto out;
    }
    goto d_top;

back:
    if (pt == 0) {
    first:
        r = 0;
        goto out;
    }
    if (r != -1) {
        goto out;
    }
    i = pt - 1;
    m = -1;
e_top:
    if (i < 0) {
        goto out;
    }
    prev = cur;
    if (i == lo) {
        done = 1;
        goto e_next;
    }
    cur = func_80070D98(l, i);
    d = func_80070CCC((Ang47 *)cur, p);
    if (d < 0 && (!f || func_80071BCC(*p, cur, prev))) {
        r = i + 1;
        *dist = d;
        goto e_next;
    }
    *dist = d;
e_next:
    i--;
    if (r == m) {
        goto e_top;
    }
out:
    if (done) {
    fail:
        r = -1;
    }
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_47", func_80070E40);
#endif

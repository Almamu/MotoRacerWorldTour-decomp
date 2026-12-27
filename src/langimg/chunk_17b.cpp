#include "common.h"
#include "psyq.h"
#include "mulshift.h"
#include "langimg/anim.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/bike.h"
#include "langimg/racepanel.h"
#include "langimg/camera.h"
#include "langimg/cockpit.h"
#include "langimg/trackvis.h"
#include "langimg/seq.h"
#include "langimg/menu.h"
#include "match.h"

// Codegen: CrashBodyStart matches only with this declared void (its result
// unused; vecmath.h's returns m)
void MatRotationYV(MATRIX *m, MATRIX *s) __asm__("MatRotationY");

/* The bike's object updated from its physics (bike.h), the cockpit view (cockpit.h), the
 * track's visibility sections (trackvis.h) and the crash's body set up on chunk_18's shapes
 * (docs/matching/issue-18-langimg-chunk17.md). */

extern "C" {
/* The overheat light's frames (cockpit.h), the file's data (0x800C4D78) */
extern int gCockpitBlink;

// Two words copied together
struct Pair17 {
    int m_00, m_04;
};

// Eight words copied together
struct Eight17 {
    int m_00[8];
};

// A pointer to member's three parts
struct Pmf17 {
    short m_delta;
    short m_index;
    void *m_pfn;
};
struct Spr17 {
    int m_00;
    int m_04;
    u8 m_08[0xC];
    MATRIX *m_14;
};

void func_8006139C(void *a, int f);
int SfxPlay(int id, int a);

int func_80063450(CobjetMotoHumain *b);
void func_80036964_own(void *o) asm("func_80036964");
void func_80035518_own(void *o, int a) asm("func_80035518");
void func_80035904_own(void *o) asm("func_80035904");
void func_8003674C_own(void *o) asm("func_8003674C");

// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_17(void *a, SVECTOR *v);
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_17b(void *a, SVECTOR *v);
void CrashBodyStep(void *o, int a);
int func_80063A30(CobjetMotoHumain *b);
void func_8007F000(Spr17 *o);
// cobjet.h's D_800CBCA0 (an int there) as the sprite it is here
extern Spr17 D_800CBCA0_spr __asm__("D_800CBCA0");
extern int D_800CBCA4;
// The clut, read as an array: its high half then has a register of its own (lui $v0, lw $a2)
extern int D_800CC2A8[];
}

static inline void VecCopyL17(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// A racer's bike, the cockpit's
static inline CobjetMotoHumain *CockpitBike(RaceEntry *e) {
    return (CobjetMotoHumain *)e->m_bike;
}

extern "C" {
void MotoShouldShiftUp(CobjetMotoHumain *b);
void func_800631A4(CobjetMotoHumain *b);
void func_80063398(CobjetMotoHumain *b);
int MotoForwardSpeed(CobjetMotoHumain *b, void *m);
int func_800B6318(void);
}

static inline void SetT17(MATRIX *m, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void SetSV17(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* A map's cell at a position; its row is unpacked into the scratchpad
 * (its number at 0x1F800000, the cells from 0x1F800004). */
int TrackVisSectionCell(TrackVisSection *m, short *pos) {
    int sh = 4;
    u8 *cells;
    int x;
    int y;

    if (m->m_cellSize == 8) {
        sh = 3;
    }
    cells = (u8 *)0x1F800004;
    x = pos[0] >> sh;
    y = pos[1] >> sh;
    if (cells[-4] != y) {
        TrackVisUnpackRow(&m->m_grid, y, (u8 *)0x1F800004);
        *(u8 *)0x1F800000 = y;
    }
    return cells[x];
}

void TrackVisSetPlayer(TrackVis *m, int i) {
    m->m_player = i;
}

/* The current list moved to the map whose range holds a position. */
void TrackVisFollow(TrackVis *m, int v) {
    m->m_progress[m->m_player] = v;
    if (m->m_00 && m->m_sections[m->m_player]) {
        while (m->m_sections[m->m_player]->m_to < v) {
            TrackVisSection *n = m->m_sections[m->m_player]->m_next;

            if (!n) {
                m->m_sections[m->m_player]->m_to = v;
                break;
            }
            m->m_sections[m->m_player] = n;
        }
        while (v < m->m_sections[m->m_player]->m_from) {
            TrackVisSection *n = m->m_sections[m->m_player]->m_prev;

            if (!n) {
                m->m_sections[m->m_player]->m_from = v;
                return;
            }
            m->m_sections[m->m_player] = n;
        }
    }
}

int TrackVisCell(TrackVis *m, short *pos) {
    TrackVisSection *c = m->m_sections[m->m_player];

    if (c) {
        return TrackVisSectionCell(c, pos);
    }
    return 1;
}

/* A row unpacked: runs of 0 or 0xFF, or all 0. */
void TrackVisUnpackRow(TrackVisGrid *r, int row, u8 *out) {
    int k = r->m_rows[row];

    if (k < 0) {
        unsigned int w = r->m_width >> 4;
        unsigned int n = r->m_width & 0xF;

        while (w) {
            w--;
            ((int *)out)[0] = 0;
            ((int *)out)[1] = 0;
            ((int *)out)[2] = 0;
            ((int *)out)[3] = 0;
            out += 16;
        }
        while (n) {
            *out++ = 0;
            n--;
        }
    } else {
        u8 *p = r->m_runs + k;

        k = *p++;

        do {
            int c = *p++;
            int len = c & 0x7F;
            int v = (c << 24) >> 31;

            do {
                *out++ = v;
            } while (--len);
        } while (--k);
    }
}

void CrashBodyStep(void *o, int a) {
    func_80036964_own(o);
    func_80035518_own(o, a);
    func_80035904_own(o);
    func_8003674C_own(o);
}

// A shape's point (chunk_18's Pt18, 0x54 bytes)
struct Pt17 {
    int m_00; // touches
    Vector3 m_04;
    Vector3 m_10; // placed
    u8 m_1C[0x14];
    int m_30;
    Pair17 m_34; // its ground
    Vector3 m_3C;
    u8 m_48[0xC];
};
struct Chan17 {
    u8 m_00[0xC];
    MATRIX *m_0C;
    u8 m_10[0x26];
    u16 m_36;
};
struct Anim17b {
    u8 m_00[0x100];
    Chan17 m_100;
};
struct Gear17 {
    u8 m_00[0x1C];
    short m_1C;
};
struct Slot17 {
    u8 m_00[4];
    Gear17 *m_04;
    Anim17b *m_08;
    u8 m_0C[0x28];
    u8 m_34;
};
struct Body17 {
    u8 m_00[0x34];
    MATRIX *m_34;
    u8 m_38[0x2C];
    Vector3 m_64;
    SVECTOR m_70;
};
struct Pose17 {
    u8 m_00[0x10];
    SVECTOR m_10;
};
// The bike the shape is of
struct Owner17b {
    u8 m_00[0x30];
    Body17 *m_30;
    u8 m_34[0x2F4];
    Slot17 m_328;
    u8 m_360[0x20];
    Pose17 *m_380;
    u8 m_384[0x40];
    int m_3C4;
    u8 m_3C8[0x16];
    s8 m_3DE;
    u8 m_3DF;
    int *m_3E0;
};
// A shape placed by its matrix (chunk_18's Shape18)
struct Shape17 {
    Pt17 *m_00;
    s8 m_04; // how many points
    u8 m_05;
    u8 m_06, m_07;
    SVECTOR m_08;
    SVECTOR m_10;
    Vector3 m_18;
    Vector3 m_24;
    SVECTOR m_30;
    Vector3 m_38;
    Vector3 m_44;
    Vector3 m_50;
    int m_5C;
    MATRIX m_60;
    MATRIX m_80;
    u8 m_A0[0x20];
    u8 m_C0, m_C1, m_C2, m_C3;
    int m_C4;
    Vector3 m_C8;
    Vector3 m_D4;
    int m_E0;
    int m_E4;
    Vector3 m_E8;
    MATRIX m_F4;
    MATRIX m_114;
    Pair17 m_134;
    Vector3 m_13C;
    u8 m_148[0xC];
    Owner17b *m_154;
    Pair17 *m_158;
    u8 m_15C[0xC];
    int m_168;
    s8 m_16C;
    u8 m_16D, m_16E, m_16F;
    u8 m_170, m_171, m_172, m_173;
};
extern "C" {
extern s8 D_800C75F4[];
void CrashBodyMatrix(Shape17 *o, Eight17 *out);
void CrashBodyStart(Shape17 *o, int unused, Pair17 *ground, int touch, Owner17b *bike,
                    SVECTOR *rot);
}

static inline void VecZero17(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void VecFromS17(Vector3 *d, SVECTOR *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void ZeroT17(MATRIX *m) {
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
}

static inline void GetT17(Vector3 *d, MATRIX *m) {
    int x = m->t[0];
    int y = m->t[1];
    int z = m->t[2];

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// m applied to v, plus its translation
static inline void Apply17(Vector3 *out, MATRIX *m, Vector3 *v) {
    VecRotate(m, v, out);
    VecAdd(out, (Vector3 *)m->t);
}

// The angles of m relative to n
static inline void Rel17(SVECTOR *out, MATRIX *a, MATRIX *b, MATRIX *m, MATRIX *n) {
    MatInverse(b, m);
    MatMul(b, n, a);
    VecRotateGte((Vector3 *)n->t, (Vector3 *)a->t);
    VecAdd((Vector3 *)a->t, (Vector3 *)b->t);
    MatAnglesXYZ(a, out);
}

static inline void Flag17(Chan17 *c) {
    c->m_36 |= 0x1000;
}

static inline void Identity17(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->t[0] = 0;
    m->m[0][2] = 0;
    m->m[0][1] = 0;
    m->m[1][1] = 0x1000;
    m->t[1] = 0;
    m->m[1][2] = 0;
    m->m[1][0] = 0;
    m->m[2][2] = 0x1000;
    m->t[2] = 0;
    m->m[2][1] = 0;
    m->m[2][0] = 0;
}

// The shape set up on its bike: placed at the bike's matrix, its points with it
void CrashBodyStart(Shape17 *o, int unused, Pair17 *ground, int touch, Owner17b *bike,
                    SVECTOR *rot) {
    int i;

    o->m_168 = 0;
    o->m_158 = ground;
    o->m_154 = bike;
    VecCopyL17(&o->m_24, &bike->m_30->m_64);
    o->m_30 = o->m_154->m_30->m_70;
    o->m_60 = *o->m_154->m_30->m_34;
    o->m_C0 = 0;
    o->m_5C = o->m_60.t[1];
    VecCopyL17(&o->m_D4, &o->m_50);
    o->m_50.vy = 0;
    o->m_08 = *rot;
    if (o->m_16C == 3) {
        o->m_08.vx = 0x66;
        o->m_08.vz = -0x12E;
    } else {
        o->m_08.vx = -0x66;
        o->m_08.vz = 0x66;
    }
    o->m_06 = 0;
    {
        Vector3 t;

        VecRotate(&o->m_60, &o->m_18, &t);
        VecAdd(&t, (Vector3 *)o->m_60.t);
        VecCopyL17(&o->m_44, &t);
        o->m_C1 = touch;
        for (i = 0; i < o->m_04; i++) {
            Pt17 *p = &o->m_00[i];

            VecRotate(&o->m_60, &p->m_04, &t);
            VecAdd(&t, (Vector3 *)o->m_60.t);
            VecCopyL17(&p->m_10, &t);
            if (touch && (p->m_30 & 1)) {
                p->m_00 = 1;
            } else {
                p->m_00 = 0;
            }
            p->m_34.m_00 = ground->m_00;
            p->m_34.m_04 = ground->m_04;
            VecCopyL17(&p->m_3C, &p->m_10);
        }
    }
    {
        Slot17 *s = &o->m_154->m_328;

        s->m_08->m_100.m_0C = &o->m_F4;
        Flag17(&s->m_08->m_100);
        s->m_34 = 1;
    }
    Identity17(&o->m_F4);
    {
        int sign;
        int x, y;
        {
            Vector3 r, d, v;
            VecFromS17(&v, &bike->m_380->m_10);
            VecShlTo(&d, &v, 12 - o->m_154->m_328.m_04->m_1C);
            sign = 0x1000;
            VecCopyL17(&r, &d);
            VecRotate(&o->m_60, &r, &o->m_E8);
            VecAdd(&o->m_E8, (Vector3 *)o->m_60.t);
        }
        y = VecLength(&o->m_D4);
        if (y & 1) {
            sign = -0x1000;
        }
        y >>= 1;
        x = y * 0x8CC / 4096;
        y = y * 0xCCC / 4096;
        {
            MATRIX m;

            MatRotationYV(&m, &o->m_60);
            if (o->m_16C == 2) {
                x >>= 1;
                y >>= 1;
            } else if (o->m_16C == 3) {
                x = 0x5000;
                y = 0x4000;
                o->m_E8.vy += 0x400;
            } else if ((u8)(o->m_16C - 4) < 2) {
                MATRIX n, l;
                Vector3 z;
                MATRIX *pl = &l;
                MATRIX *pn = &n;

                x >>= 4;
                z.vx = 0;
                z.vy = 0;
                z.vz = 0;
                MatLookAt(pl, &z, &o->m_D4);
                MatRotationYV(pn, pl);
                m = n;
                o->m_08.vx = 0;
                o->m_08.vz = 0;
            }
            {
                Vector3 w, v;

                ZeroT17(&m);
                v.vx = sign;
                v.vy = x;
                v.vz = y;
                Apply17(&w, &m, &v);
                VecCopyL17(&o->m_D4, &w);
            }
            if (bike->m_3DE) {
                o->m_C4 = D_800C75F4[o->m_16C];
                TrackStart((AnimTrackPlayer *)bike->m_360, (AnimTrack *)bike->m_3E0[o->m_C4],
                           gTimerGameTime, o->m_154->m_3C4);
            }
            {
                MATRIX m;

                MatRotationYV(&m, &o->m_60);
                o->m_80 = m;
            }
            {
                SVECTOR r;
                MATRIX a, b;
                SVECTOR q;

                Rel17(&q, &a, &b, &o->m_80, &o->m_60);
                r = q;
                o->m_10 = r;
            }
            {
                Vector3 t;

                GetT17(&t, &o->m_60);
                VecCopyL17(&o->m_13C, &t);
            }
            o->m_134.m_00 = ground->m_00;
            o->m_134.m_04 = ground->m_04;
            o->m_114 = o->m_60;
            o->m_C2 = 0;
            o->m_C3 = 0;
            o->m_16D = 0;
            o->m_16F = 0;
            o->m_170 = 0;
            o->m_171 = 0;
            o->m_173 = 0;
            o->m_E4 = VecLength(&o->m_D4);
            VecZero17(&o->m_38);
            o->m_07 = 0;
            o->m_172 = o->m_173;
            VecCopyL17(&o->m_C8, &o->m_D4);
            o->m_E0 = o->m_E4;
        }
    }
}

// The body's matrix (0x20 bytes) copied out, to the bike's model's
void CrashBodyMatrix(Shape17 *o, Eight17 *out) {
    *out = *(Eight17 *)&o->m_60;
}

/* chunk_18's head, to MatRotationSV_18, this file's deferred inline (docs/source_files.md) */

/* The game's code built with GCC 2.91.66 (docs/matching/issue-19-langimg-chunk18.md). */

extern "C" {
struct Sound18 {
    void *m_00;
};
// A point of a shape (0x54 bytes)
struct Pt18 {
    int m_00;
    Vector3 m_04; // in the shape
    Vector3 m_10; // placed
    Vector3 m_1C;
    int m_28;
    u8 m_2C[4];
    int m_30;
    struct Sound18 m_34; // its ground
    u8 m_38[0x10];
    Vector3 m_48; // the ground's normal
};
// A shape placed by its matrix
struct Shape18 {
    Pt18 *m_00;
    s8 m_04; // how many points
    u8 m_05;
    s8 m_06; // how many touched last frame
    u8 m_07;
    SVECTOR m_08; // its spin
    SVECTOR m_10;
    Vector3 m_18;
    u8 m_24[0x14];
    Vector3 m_38; // last frame's position
    Vector3 m_44; // its centre
    Vector3 m_50; // its speed
    u8 m_5C[4];
    MATRIX m_60;
    MATRIX m_80;
    u8 m_A0[0x21];
    s8 m_C1;
    s8 m_C2; // touching
    s8 m_C3; // touching more points than last frame
    u8 m_C4[4];
    Vector3 m_C8;
    Vector3 m_D4; // its speed
    int m_E0;
    int m_E4;
    Vector3 m_E8;
    MATRIX m_F4;
    MATRIX m_114;
    Sound18 m_134;
    u8 m_138[0x10];
    Vector3 m_148; // the ground's normal
    struct Bike18 *m_154;
    Sound18 *m_158;
    Vector3 m_15C;
    s8 *m_168;
    s8 m_16C;
    u8 m_16D, m_16E, m_16F;
    u8 m_170, m_171, m_172, m_173;
};
struct Ref18 {
    u8 m_00[0x10];
    int m_10;
};
struct Chan18 {
    u8 m_00[4];
    Ref18 *m_04;
    u8 m_08[4];
    int m_0C;
    u8 m_10[0x26];
    u16 m_36;
};
struct Anim18 {
    u8 m_00[0x100];
    Chan18 m_100;
    u8 m_138[4];
    Vector3 *m_13C;
    u8 m_140[0x7C];
    Vector3 *m_1BC;
};
struct Lim18 {
    u8 m_00[0x1C];
    s16 m_1C;
};
// Three signed 10-bit values in a word
struct Pack18 {
    int x : 10;
    int y : 10;
    int z : 10;
};
struct Bits18 {
    u8 m_00[8];
    Pack18 m_08;
    Pack18 m_0C;
};
struct Pose18 {
    u8 m_00[0x10];
    SVECTOR m_10;
    SVECTOR m_18;
};
struct Rig18 {
    u8 m_00[4];
    Bits18 *m_04;
    u8 m_08[8];
    Pose18 *m_10;
};
struct Slot18 {
    u8 m_00[4];
    Lim18 *m_04;
    Anim18 *m_08;
    u8 m_0C[0x28];
    u8 m_34;
};
struct Body18 {
    u8 m_00[0x64];
    Vector3 m_64;
};
struct Bike18 {
    u8 m_00[0x30];
    Body18 *m_30;
    u8 m_34[0x155];
    s8 m_189;
    u8 m_18A[0x19E];
    Slot18 m_328;
    u8 m_360[0x10];
    Rig18 m_370;
};

struct Own18 {
    u8 m_00[0x154];
    Bike18 *m_154;
    Sound18 *m_158;
    u8 m_15C[0x13];
    u8 m_16F[5];
};

int CollPosMove_18(Sound18 *s, Vector3 *v) asm("CollPosMove");
int CollFaceHeight_18(void *s, Vector3 *v, Vector3 *n) asm("CollFaceHeight");
void func_80096E28(void *e, Vector3 *out, int shift);
void func_80035518(Shape18 *o);

void func_8003674C(Shape18 *o);
void func_80036850(Own18 *o);
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_18(void *a, SVECTOR *v);
}

static inline void VecCopyL18(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline int Abs18(int x) {
    return x < 0 ? -x : x;
}

// The matrix is reached through a pointer (its translation at 0x14), the
// outer loop is a do-while (with the goto form the saved registers rotated)
// and the hit flag is set after its call. Each axis of the push keeps the
// larger in size of the old and the new, written out (as an inline taking
// both the registers of the old and the new were swapped).
void func_80035518(Shape18 *o) {
    MATRIX *m = &o->m_60;
    Vector3 pos, acc, a, b, c, d;
    int moved, iter;
    Pt18 *p;
    int i;

    {
        int x = m->t[0];
        int y = m->t[1];
        int z = m->t[2];

        iter = 0;
        pos.vx = x;
        pos.vy = y;
        pos.vz = z;
    }
    do {
        p = o->m_00;
        moved = 0;
        acc.vx = 0;
        acc.vy = 0;
        acc.vz = 0;
        for (i = 0; i < o->m_04; i++, p++) {
            int k, hit;

            k = 0;
            do {
                int r;

                hit = 0;
                {
                    int x = p->m_10.vx;
                    int y = p->m_10.vy;
                    int z = p->m_10.vz;

                    a.vx = x;
                    a.vy = y;
                    a.vz = z;
                    b.vx = x;
                    b.vy = y;
                    b.vz = z;
                }
                r = CollPosMove_18(&p->m_34, &a);
                if (r == -1) {
                    int h = CollFaceHeight_18(p->m_34.m_00, &a, &p->m_48);

                    VecShr(&p->m_48, 12);
                    if (a.vy < h) {
                        hit = 2;
                        a.vy = h;
                    }
                } else {
                    func_80096E28((char *)p->m_34.m_00 + (r * 4 + 0x1C), &p->m_48, 14);
                    hit = 1;
                }
                VecSubTo(&c, &b, &a);
                k++;
            } while (0x19000 < VecLength(&c) && k < 50);
            if (hit) {
                int l;

                VecShrTo(&c, &p->m_48, 2);
                VecCopyL18(&p->m_1C, &c);
                VecSubTo(&c, &b, &a);
                l = VecDotFix(&c, &p->m_1C) - 10;
                d = p->m_1C;
                VecMul(&d, l + (l >> 3));
                VecShr(&d, 12);
                VecSub(&c, &d);
                VecAdd(&a, &c);
                p->m_00 = 1;
                VecSub(&a, &b);
                acc.vx = Abs18(a.vx) > Abs18(acc.vx) ? a.vx : acc.vx;
                acc.vy = Abs18(a.vy) > Abs18(acc.vy) ? a.vy : acc.vy;
                acc.vz = Abs18(a.vz) > Abs18(acc.vz) ? a.vz : acc.vz;
                moved++;
            }
        }
        iter++;
        p = o->m_00;
        for (i = 0; i < o->m_04; i++, p++) {
            VecAdd(&p->m_10, &acc);
        }
        VecAdd(&pos, &acc);
    } while (moved && iter < 3);
    {
        Vector3 *s = &pos;
        int x = s->vx;
        int y = s->vy;
        int z = s->vz;

        m->t[0] = x;
        m->t[1] = y;
        m->t[2] = z;
    }
}

extern "C" {
void func_80035904(Shape18 *o);
}

// The shape's spin as a rotation into r. Group D74: as an inline, &r is built again at the call
// (written in the case, CSE keeps it in a saved register for the inline's uses as well).
static inline void Rot0_18(MATRIX *r, Shape18 *o) {
    MatRotationSV_18(r, &o->m_08);
}

// The shape turned by its spin about its centre (func_80035904's case 0), r, d and rc the
// case's. Group D53: as an inline, &r and &rc are built again at each call and c and r.t kept in
// saved registers, as the original's (written in the case, CSE gives &r's uses one pseudo); r, d
// and rc passed in keep the original's frame and slots (as the inline's own, the frame is 8
// bytes smaller), n the inline's own. Group D74: the spin's rotation called first, from the
// case, and d's address passed again as dv (set in the case after that call, so it doesn't
// cross it): d's address in a saved register for the VecSubTo, as the original's.
static inline void Turn0_18(Shape18 *o, MATRIX *r, Vector3 *d, Vector3 *rc, Vector3 *dv) {
    MATRIX n;
    Vector3 *c;
    Vector3 *t;

    c = &o->m_44;
    r->t[0] = r->t[1] = r->t[2] = 0;
    VecRotate(r, c, rc);
    t = (Vector3 *)r->t;
    VecAdd(rc, t);
    VecSubTo(dv, c, rc);
    VecCopyL18(t, d);
    MatMul(r, &o->m_60, &n);
    VecRotateGte((Vector3 *)o->m_60.t, (Vector3 *)n.t);
    VecAdd((Vector3 *)n.t, t);
    o->m_60 = n;
}

// The shape's spin as a matrix
static inline void SpinM18(MATRIX *d, Shape18 *o) {
    MATRIX r;

    MatRotationSV_18(&r, &o->m_08);
    r.t[0] = r.t[1] = r.t[2] = 0;
    *d = r;
}

// The shape's spin given a turn by q
static inline void Kick18(Shape18 *o, Quaternion *q, MATRIX *m) {
    QuatMatrix(q, m);
    o->m_08.vx *= 3;
    o->m_08.vy *= 3;
    o->m_08.vz *= 3;
    // The angles added in. Group D74b: the spin's x and y read through a (set after the call)
    // between the call and the angles' copy, z first after it: the original's loads, ahead of the
    // copy, and its stores after all three adds. Through an a += b inline taking &d, d's address
    // was that inline's argument copy, and CSE reused it for the pivot's d (the same slot), whose
    // saved register then was set here.
    {
        SVECTOR d;
        SVECTOR *a;
        int x, y, z;

        {
            SVECTOR w;

            MatAnglesXYZ(m, &w);
            a = &o->m_08;
            x = a->vx;
            y = a->vy;
            d = w;
        }
        z = a->vz;
        x += d.vx;
        y += d.vy;
        z += d.vz;
        a->vx = x;
        a->vy = y;
        a->vz = z;
    }
    o->m_08.vx = o->m_08.vx >> 2;
    o->m_08.vy = o->m_08.vy >> 2;
    o->m_08.vz = o->m_08.vz >> 2;
}

// The pivot's two halves (the default case's): r.t = c - (r c), returning &r.t; then the shape
// turned by r. Group D74: called in two blocks of the case, so d and n share a slot, with d's
// address passed again as dv and r.t's kept from the first to the second (both in saved
// registers, as the original's; through a macro neither is).
static inline Vector3 *PivA18(MATRIX *r, Vector3 *c, Vector3 *d, Vector3 *rc, Vector3 *dv) {
    Vector3 *t;

    r->t[0] = r->t[1] = r->t[2] = 0;
    VecRotate(r, c, rc);
    t = (Vector3 *)r->t;
    VecAdd(rc, t);
    VecSubTo(dv, c, rc);
    VecCopyL18(t, d);
    return t;
}

static inline void PivB18(Shape18 *o, MATRIX *r, MATRIX *n, Vector3 *t) {
    MatMul(r, &o->m_60, n);
    VecRotateGte((Vector3 *)o->m_60.t, (Vector3 *)n->t);
    VecAdd((Vector3 *)n->t, t);
    o->m_60 = *n;
}

// The first half of the pivot about pts[0]'s contact point (cases 1 and 2, r.t already zeroed by
// SpinM18). Group D74b: the point's address written at each use, so it's read again from pts[0]
// each time, as the original's (a parameter of its own is kept in a register).
static inline Vector3 *PivS18(MATRIX *r, Pt18 **p, Vector3 *d, Vector3 *rc, Vector3 *dv) {
    Vector3 *t;

    VecRotate(r, &p[0]->m_10, rc);
    t = (Vector3 *)r->t;
    VecAdd(rc, t);
    VecSubTo(dv, &p[0]->m_10, rc);
    VecCopyL18(t, d);
    return t;
}

// One frame of the shape's flight against the ground its points touch
// Group X2: the kick's matrix and the friction vector passed through block-local pointers (131 ->
// 123 aligned).
// Group X3: both QuatFromAxis angles cast to short, as the original's sll/sra before each call
// (123 -> 121 aligned).
// Group D32 (121 -> 115 aligned): case 0's pivot through PivotU18. Left there: &r is kept (the
// inline's r) and &d and r.t built again, the original the other way round.
// Group D53 (115 -> 111 aligned, 914 instructions): case 0 through Turn0_18: its &r, &rc, c and
// r.t as the original's. Left there: &d is folded into VecSubTo's argument (the original keeps it
// in $s0).
// Group D74 (111 -> 72 aligned, 914 instructions): case 0's &d in $s0 (Rot0_18, dv); the default
// case's pivot through PivA18/PivB18; the product k * 2500 kept in k; the tail's four vector
// addresses through pointers set at its top and the translation's copies through &o->m_60 (all
// in saved registers, as the original's). Left: cases 1 and 2.
// Group D74b (72 -> 0 aligned, matched): cases 1 and 2's pivot through PivS18/PivB18 in two blocks
// (d's and rc's addresses set in the case: in saved registers, as the original's), case 2's kick
// through a block-local pointer to r (r's address kept from QuatMatrix to MatMul), the spin's sum
// as Kick18's comment says, and each angle's last steps in one expression (case 2's in the call's
// argument, case 1's divisor after the product's shift): their registers.
void func_80035904(Shape18 *o) {
    Pt18 *pts[20];
    Vector3 nrm;
    Vector3 vel;
    Vector3 *sp;
    int n, i;
    int dt = gTimerFrameMs;
    int vy;

    dt = (dt << 12) / 33;
    i = 0;
    n = 0;
    {
        Pt18 *p;
        Pt18 **q;

        if (i < o->m_04) {
            p = o->m_00;
            q = pts;
            do {
                if (p->m_00) {
                    *q++ = p;
                    n++;
                }
                i++;
                p++;
            } while (i < o->m_04);
        }
    }
    vel = o->m_50;
    if (vel.vy < 100) {
        vel.vy -= 200;
    }
    vy = o->m_50.vy;
    if (o->m_C1) {
        if (n >= 3) {
            o->m_C1 = 0;
        } else if (n == 1) {
            if ((pts[0]->m_30 & 1) == 0) {
                o->m_C1 = 0;
            }
        } else if (n == 2) {
            if ((pts[1]->m_30 & 1) == 0) {
                o->m_C1 = 0;
            }
            if ((pts[0]->m_30 & 1) == 0) {
                o->m_C1 = 0;
            }
        }
    }
    if (n == 0) {
        o->m_C2 = 0;
    } else {
        o->m_C2 = 1;
    }
    switch (n) {
    case 0: {
        MATRIX r;
        Vector3 d;
        Vector3 rc;

        Vector3 *dv;

        // dv set after the rotation's call: it takes $s0 ahead of c
        Rot0_18(&r, o);
        dv = &d;
        Turn0_18(o, &r, &d, &rc, dv);
    }
        sp = &o->m_50;
        break;
    case 2:
        VecCopyL18(&nrm, &pts[0]->m_1C);
        VecAdd(&nrm, &pts[1]->m_1C);
        VecNormalize(&nrm);
        sp = &o->m_50;
        if (VecDotFix(&nrm, sp) > 0) {
            pts[0]->m_00 = 0;
            pts[1]->m_00 = 0;
            break;
        }
        {
            Vector3 v, a, b, c0, c1, e;

            v = vel;
            VecNormalize(&v);
            a = pts[0]->m_10;
            VecSub(&a, &o->m_44);
            b = pts[1]->m_10;
            VecSub(&b, &o->m_44);
            VecCrossFix(&c0, &vel, &a);
            VecCrossFix(&c1, &vel, &b);
            e = pts[0]->m_10;
            VecSub(&e, &pts[1]->m_10);
            VecNormalize(&e);
            if (VecDotFix(&c0, &c1) < 0 || o->m_C1) {
                Vector3 f;
                Quaternion q;
                int k;

                VecCrossFix(&f, &e, &a);
                VecNormalize(&f);
                k = VecDotFix(&f, &vel) * 0x66 >> 12 << 12;
                QuatFromAxis(
                    &q, &e,
                    (short)(0x1000 -
                            ((k / ((pts[0]->m_28 + pts[1]->m_28) >> 1) << 12) / 12868 & 0xFFF)));
                {
                    MATRIX r;
                    Vector3 *t;

                    {
                        MATRIX *pr = &r;

                        Kick18(o, &q, pr);
                    }
                    SpinM18(&r, o);
                    {
                        Vector3 d, rc;

                        Vector3 *dw = &d;
                        Vector3 *pc = &rc;

                        t = PivS18(&r, pts, &d, pc, dw);
                    }
                    {
                        MATRIX n;

                        PivB18(o, &r, &n, t);
                    }
                }
                pts[0]->m_00 = 0;
                pts[1]->m_00 = 0;
                break;
            }
            if (VecDotFix(&vel, &e) > 0) {
                pts[1]->m_00 = 0;
            } else {
                pts[0]->m_00 = 0;
                pts[0] = pts[1];
            }
        }
    case 1: {
        Vector3 c, ax, t;
        Quaternion q;
        int k;

        VecCopyL18(&nrm, &pts[0]->m_1C);
        c = o->m_44;
        VecSub(&c, &pts[0]->m_10);
        VecCrossFix(&ax, &c, &vel);
        VecNormalize(&ax);
        VecCrossFix(&t, &ax, &c);
        VecNormalize(&t);
        sp = &o->m_50;
        k = VecDotFix(sp, &t) * 0x66 >> 12 << 12;
        k /= pts[0]->m_28;
        k = (k << 12) / 12868;
        if (k > 0x1000) {
            k = 0x1000;
        }
        QuatFromAxis(&q, &ax, (short)k);
        {
            MATRIX r;
            Vector3 *t;

            {
                MATRIX *pr = &r;

                Kick18(o, &q, pr);
            }
            SpinM18(&r, o);
            {
                Vector3 d, rc;

                Vector3 *dw = &d;

                t = PivS18(&r, pts, &d, &rc, dw);
            }
            {
                MATRIX n;

                PivB18(o, &r, &n, t);
            }
        }
        pts[0]->m_00 = 0;
        break;
    }
    default: {
        Vector3 f, c;
        int k;

        f.vx = 0;
        f.vy = 0;
        f.vz = 0;
        nrm.vx = 0;
        nrm.vy = 0;
        nrm.vz = 0;
        for (i = 0; i < n; i++) {
            VecAdd(&nrm, &pts[i]->m_1C);
        }
        VecDiv(&nrm, n);
        VecNormalize(&nrm);
        o->m_50.vy -= 0x4C8;
        for (i = 0; i < n; i++) {
            pts[i]->m_00 = 0;
        }
        sp = &o->m_50;
        {
            Vector3 *pf = &f;

            VecMulTo(pf, &nrm, VecDotFix(&nrm, sp));
        }
        VecShr(&f, 12);
        VecSub(sp, &f);
        k = 2500;
        k = (int)((u32)VecLength(&f) >> 12) * k;
        k /= 25;
        if (k > 2500) {
            k = 2500;
        }
        VecMul(&f, k);
        VecShr(&f, 12);
        if ((u32)VecLength(&f) > 1000) {
            VecSub(sp, &f);
            c.vx = 0;
            c.vy = 0;
            c.vz = 0;
            for (i = 0; i < n; i++) {
                VecAdd(&c, &pts[i]->m_10);
            }
            do {
                VecDiv(&c, n);
            } while (0);
            {
                MATRIX r;
                Vector3 *t;

                Rot0_18(&r, o);
                {
                    Vector3 d, rc;

                    Vector3 *dw = &d;

                    t = PivA18(&r, &c, &d, &rc, dw);
                }
                {
                    MATRIX n;

                    PivB18(o, &r, &n, t);
                }
            }
        }
        break;
    }
    }
    {
        Vector3 pos, d, c, b, a;
        // set first, each keeps a saved register of its own (pa $s2 to pd $s3, as the original's)
        MATRIX *m = &o->m_60;
        Vector3 *pd = &d;
        Vector3 *pc = &c;
        Vector3 *pb = &b;
        Vector3 *pa = &a;

        pos.vx = m->t[0];
        pos.vy = m->t[1];
        pos.vz = m->t[2];
        VecMulTo(pa, sp, 0x66);
        VecShrTo(pb, pa, 12);
        VecMulTo(pc, pb, dt);
        VecShrTo(pd, pc, 12);
        VecAdd(&pos, pd);
        if (n != 0 && o->m_06 != n) {
            o->m_C3 = 1;
        } else {
            o->m_C3 = 0;
        }
        if (o->m_C3) {
            o->m_16F = vy;
        }
        o->m_06 = n;
        o->m_50.vy -= dt * 0x4C8 >> 12;
        m->t[0] = pos.vx;
        m->t[1] = pos.vy;
        m->t[2] = pos.vz;
        VecSubTo(&d, &o->m_38, &pos);
        if ((u32)VecLength(&d) < 1000) {
            o->m_07 = 1;
        }
        VecCopyL18(&o->m_38, &pos);
        if (o->m_C2 || (u32)VecLength(sp) < 1000) {
            o->m_08.vx = o->m_08.vx * 0x36B >> 10;
            o->m_08.vy = o->m_08.vy * 0x36B >> 10;
            o->m_08.vz = o->m_08.vz * 0x36B >> 10;
            d = o->m_50;
            VecMul(&d, 0x1F0);
            VecShr(&d, 12);
            VecSub(sp, &d);
        }
    }
}

void func_8003674C(Shape18 *o) {
    Vector3 t;
    int i;

    for (i = 0; i < o->m_04; i++) {
        Pt18 *p = &o->m_00[i];

        VecRotate(&o->m_60, &p->m_04, &t);
        VecAdd(&t, (Vector3 *)o->m_60.t);
        VecCopyL18(&p->m_10, &t);
    }
    VecRotate(&o->m_60, &o->m_18, &t);
    VecAdd(&t, (Vector3 *)o->m_60.t);
    VecCopyL18(&o->m_44, &t);
}

static inline Chan18 *Chan18Of(Slot18 *a) {
    return &a->m_08->m_100;
}

void func_80036850(Own18 *o) {
    Slot18 *a = &o->m_154->m_328;
    Chan18 *c;

    Chan18Of(a)->m_36 &= ~0x1000;
    c = Chan18Of(a);
    if (!(c->m_36 & 0x1000)) {
        c->m_0C = c->m_04 ? c->m_04->m_10 : 0;
    }
    a->m_34 = 0;
    if (o->m_158->m_00) {
        Vector3 v = o->m_154->m_30->m_64;

        CollPosMove_18(o->m_158, &v);
        o->m_154->m_30->m_64.vy = CollFaceHeight_18(o->m_158->m_00, &v, 0);
    }
    o->m_16F[0] = 0;
    o->m_16F[1] = 0;
    o->m_16F[2] = 0;
    o->m_16F[3] = 0;
    o->m_16F[4] = 0;
}

extern "C" {
extern s8 D_800C75FC[];
extern s8 D_800C7601[];
void func_80036964(Shape18 *o);
}

static inline void VecFromS18(Vector3 *d, SVECTOR *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void Apply18(Vector3 *out, MATRIX *m, Vector3 *v) {
    VecRotate(m, v, out);
    VecAdd(out, (Vector3 *)m->t);
}

static inline void Rot18(MATRIX *m, SVECTOR *v) {
    MatRotation(m, v->vx, v->vy, v->vz);
}

// Each store through a pointer of its own: CSE folds only a pointer's offset-0 access to the
// address it knows (sp+0xC4..), so the stores are 0xC4($sp).. and &m keeps fewer references,
// taking $s2 after the aim's f, as the original's (group D78)
static inline void ZeroT18(MATRIX *m) {
    long *t = m->t;

    *t = 0;
    t = &m->t[1];
    *t = 0;
    t = &m->t[2];
    *t = 0;
}

// The flight frame's rotation through an inline: &m is passed fresh, as the original's, and not
// merged with the aim's &a at the same slot (group D61)
static inline void RotSV18(MATRIX *m, SVECTOR *a) {
    MatRotationSV_18(m, a);
}

// The product's translation turned and moved by the shape's: nt and m_80.t passed fresh, as the
// original's; mt (o->m_114.t) the caller's, kept in a spill slot (group D61)
static inline void TAddO18(Vector3 *nt, Vector3 *mt, Shape18 *o) {
    VecRotateGte(mt, nt);
    VecAdd(nt, (Vector3 *)o->m_80.t);
}

// The fall's step; &o->m_E8 taken at the add, where the original computes it (and spills it).
// Group D74: b's address set through *pb, the caller's pointer (as a pointer of the inline's own,
// integrate puts the constant address in at each use), so it is one pseudo in $s3 for both
// calls, kept for the aim's e (the same slot; the caller sets it again to &e).
// VecMulTo called as void: with its $v0 result, the call's set of $v0 is in the m_D4.vy sum's
// stretched lifetime and local alloc gives the sum $v1 (the original's $v0) (group D78b).
void VecMulToV(Vector3 *d, Vector3 *s, int k) __asm__("VecMulTo");
static inline void Fall18(Shape18 *o, Vector3 *sp, Vector3 **pb) {
    Vector3 a, b;

    *pb = &b;
    VecMulToV(*pb, sp, 0xCC);
    VecShrTo(&a, *pb, 12);
    VecAdd(&o->m_E8, &a);
}

// m's translation set to v. Group D74: through the matrix's address, so the stores are 0x14($s4)..
// off &o->m_114 (kept for the aim's Apply18), as the original's; VecCopyL18 into m_114.t keeps
// that address apart (a spilled pointer, reloaded for the copy).
static inline void SetT18(MATRIX *m, Vector3 *v) {
    int x = v->vx, y = v->vy, z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void Aim18(Shape18 *o, Vector3 *pos, Vector3 *e, Vector3 *a, SVECTOR *u, Vector3 *b,
                         Vector3 *c, Vector3 *d, Rig18 *r, MATRIX *m, Vector3 *pe) {
    SVECTOR w;
    Vector3 f, g;

    {
        Pack18 p = r->m_04->m_08;
        int x = p.x, y = p.y, z = p.z;

        u->vx = x * 4;
        u->vy = y * 4;
        u->vz = z * 4;
    }
    {
        Pack18 p = r->m_04->m_0C;
        int x = p.x, y = p.y, z = p.z;

        w.vx = x * 4;
        w.vy = y * 4;
        w.vz = z * 4;
    }
    Rot18(m, u);
    ZeroT18(m);
    Vector3 *pf = &f;
    VecAddTo(pf, b, d);
    VecCopyL18(e, pf);
    f = *e;
    Vector3 *pg = &g;
    VecAddTo(pg, a, c);
    VecCopyL18(e, pg);
    Apply18(pg, m, e);
    VecAdd(pg, pf);
    SetT18(&o->m_114, pe);
    Apply18(pos, &o->m_114, &g);
}

// |v| < k, branchless. A workaround: the field and the test pinned to $v1 and $a0, the original's
// (the sign then takes $v0, and m_168's pointer, live across, $a1) (group D78)
#define ABSLT18(v, k) \
    ({ \
        register int x_ asm("$3") = (v); \
        int s_ = x_ >> 31; \
        register int c_ asm("$4"); \
        x_ ^= s_; \
        x_ -= s_; \
        c_ = x_ < (k); \
        c_; \
    })

// One frame of the shape's flight: moved by its speed, turned, and landed
void VecShlToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShlTo");
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");
// Matched over groups X2-D78b (docs/matching/issue-19-langimg-chunk18.md). The original keeps a
// second copy of &o->m_D4 in a spill slot (0xDC) for the else branch's four calls: GCSE's PRE copy
// of sp, kept apart by the OPAQUE(sp) below (group D78b).
void func_80036964(Shape18 *o) {
    Vector3 *sp = &o->m_D4;
    Vector3 *p20;
    Vector3 *pn;
    int hit;

    o->m_171 = 0;
    o->m_172 = o->m_173;
    VecCopyL18(&o->m_C8, sp);
    o->m_E0 = o->m_E4;
    if (o->m_154->m_189 < -2) {
        o->m_D4.vx = 0;
        o->m_D4.vz = 0;
    }
    o->m_D4.vy -= 0x7F8;
    Fall18(o, sp, &p20);
    {
        MATRIX n, m;

        RotSV18(&m, &o->m_10);
        m.t[0] = m.t[1] = m.t[2] = 0;
        o->m_114 = m;
        MatMul(&o->m_80, &o->m_114, &n);
        TAddO18((Vector3 *)n.t, (Vector3 *)o->m_114.t, o);
        o->m_114 = n;
    }
    {
        int k = 0xC00;

        o->m_10.vx = o->m_10.vx * k >> 12;
        o->m_10.vz = o->m_10.vz * k >> 12;
    }
    Vector3 pos;
    {
        Vector3 e;
        Vector3 a;
        SVECTOR u;
        MATRIX *pm;
        Vector3 c, b, d;
        Bike18 *bk = o->m_154;
        int k = 12 - bk->m_328.m_04->m_1C;
        Rig18 *r = &bk->m_370;
        if (1) {
            Vector3 t, v, w;

            VecFromS18(&v, &r->m_10->m_18);
            VecShlToV(&t, &v, k);
            VecCopyL18(&a, &t);
            VecFromS18(&w, &r->m_10->m_10);
            VecShlToV(&t, &w, k);
            VecCopyL18(&b, &t);
            VecShlToV(&t, o->m_154->m_328.m_08->m_1BC, k);
            VecCopyL18(&c, &t);
            VecShlToV(&t, o->m_154->m_328.m_08->m_13C, k);
            VecCopyL18(&d, &t);
            MATRIX m;
            pm = &m;
        }
        hit = 0;
        // &e as a constant, so the inline's field stores fold to 0x24($sp).., while CSE gives its
        // calls p20's $s3, still holding sp+0x20 from the fall (groups D74, D77)
        Aim18(o, &pos, &e, &a, &u, &b, &c, &d, r, pm, &o->m_E8);
    }
    Vector3 last = pos;
    VecCopyL18(&o->m_15C, &pos);
    {
        int r = CollPosMove_18(&o->m_134, &pos);
        // One pointer for &o->m_148 from here to the hit block, set before the test (the original's
        // is in the bne's delay slot, common to both arms) (group D77)
        pn = &o->m_148;

        // A workaround: the -1 pinned to $v1, so r keeps CollPosMove_18's $v0 into the else, as the
        // original's (local alloc gave the -1 $v0 first, and r a copy in $a0) (group D78)
        register int m1 asm("$3") = -1;

        if (r == m1) {
            int h = CollFaceHeight_18(o->m_134.m_00, &pos, pn) + 0x333;

            VecShr(pn, 12);
            if (pos.vy < h) {
                pos.vy = h;
                hit = 2;
            }
        } else {
            // hit = 1 after the call: the scheduler moves it above the call, between the argument
            // moves and the address, as the original's. The do keeps pn's references weighted, so
            // it takes $s1 and the hit block's n $s2 (group D78b)
            do {
                func_80096E28((char *)o->m_134.m_00 + (r * 4 + 0x1C), pn, 14);
                hit = 1;
            } while (0);
        }
    }
    if (hit) {
        Vector3 d, n, e;
        int l;

        d = last;
        VecSub(&d, &pos);
        l = VecDotFix(&d, pn) - 10;
        // A workaround: l set a second time, so sched1 doesn't raise the - 10 (a pseudo set once
        // is a "birth" and is placed late), which then comes right after the call, as the
        // original's, above n's address (group D78b)
        OPAQUE(l);
        n = o->m_148;
        VecMul(&n, l >> 2);
        VecShr(&n, 14);
        VecSub(&d, &n);
        if (hit == 1) {
            VecSub(&d, &n);
        }
        VecAdd(&pos, &d);
        VecSubTo(&e, &pos, &last);
        VecAdd(&o->m_E8, &e);
        l = VecDotFix(sp, pn);
        // Field by field through pn: the first load folds to 0x148($s6), the others stay 0x4($s1).., as
        // the original's (group D77)
        // The first load off o, the others through pn, as the original's (0x148($s6), 0x4($s1)..)
        {
            int x = o->m_148.vx, y = pn->vy, z = pn->vz;

            n.vx = x;
            n.vy = y;
            n.vz = z;
        }
        VecMul(&n, l >> 2);
        VecShr(&n, 14);
        // A workaround: sp set here (an empty asm) on every path to the else, which reads
        // &o->m_D4 afresh. GCSE's PRE replaces those reads with a copy of sp made after sp's set
        // at the top, and the final copy propagation can't fold the copy back into sp past this
        // set: the copy gets no register and is spilled at 0xDC, stored at 0x78 and reloaded at
        // each of the else's calls, as the original's. A plain sp = &o->m_D4 here becomes a copy
        // of PRE's register, which copy propagation then puts in the turn's uses (group D78b).
        OPAQUE(sp);
        if ((u8)(o->m_16C - 4) < 2) {
            int u;

            e.vx = o->m_D4.vx;
            e.vy = 0;
            e.vz = o->m_D4.vz;
            u = (u32)VecLength(&e) >> 12;
            if (u >= 2) {
                if (hit != 2) {
                    goto turn;
                }
                o->m_10.vy += (u << 12) / 360;
            }
            if (hit == 2) {
                VecShr(&n, 1);
            }
        turn:
            VecSub(sp, &n);
            {
                // b first: the original's b at 0x60 and a at 0x70 (group D61)
                Vector3 b, a;

                // b's address set before VecMulTo (its 0xF33 then comes before the call, its set
                // in the call's delay slot), kept past VecDivTo in $s0, while the copy reads b
                // itself: 0x60($sp)..0x68($sp), as the original's (group D78)
                Vector3 *pb = &b;

                VecMulTo(&a, sp, 0xF33);

                VecDivToV(pb, &a, 0x1000);
                // The first store off o (0xD4($s6)), the others through sp ($s5): CSE no longer
                // knows sp's value past the OPAQUE (group D78b)
                {
                    int x = b.vx, y = b.vy, z = b.vz;

                    o->m_D4.vx = x;
                    sp->vy = y;
                    sp->vz = z;
                }
            }
            if (hit == 1 && o->m_168 && !ABSLT18(o->m_D4.vx, 3001) && !ABSLT18(o->m_D4.vz, 3001) &&
                *o->m_168 != -1 && o->m_154->m_189 == -2) {
                o->m_16D = hit;
                o->m_168 = D_800C7601 + o->m_16C * 10;
            }
            if (o->m_168 && ABSLT18(o->m_D4.vx, 1000) && ABSLT18(o->m_D4.vz, 1000) &&
                *o->m_168 != -1) {
                o->m_16D = 1;
            }
        } else {
            // &o->m_D4, not sp: PRE's copy (see the OPAQUE above)
            VecSub(&o->m_D4, &n);
            VecShrTo(&e, &n, 1);
            VecSub(&o->m_D4, &e);
            VecMul(&o->m_D4, 0xDAC);
            VecShr(&o->m_D4, 12);
        }
        if (o->m_154->m_189 >= 0) {
            int c = o->m_16C;

            // Two empty arms, then the landing: the 2 is kept in $a1 for both its tests and
            // c == 2's arm comes first, as the original's (group D63)
            if (c == 2 && hit == 1) {
            } else if ((u8)(o->m_16C - 4) < 2 && hit == 1) {
            } else {
                if (hit == 2) {
                    o->m_168 = D_800C75FC + c * 10;
                } else {
                    o->m_168 = D_800C7601 + c * 10;
                }
                o->m_154->m_189 = -1;
            }
        }
        if (!o->m_172) {
            o->m_171 = 1;
            o->m_170++;
        }
        if (o->m_173 < 0xFF) {
            o->m_173++;
        }
    } else {
        o->m_173 = 0;
        o->m_D4.vx *= 0xFD2;
        o->m_D4.vz *= 0xFD2;
        o->m_D4.vx >>= 12;
        o->m_D4.vz >>= 12;
    }
    o->m_E4 = VecLength(sp);
    SetT18(&o->m_114, &o->m_E8);
}

void MatRotationSV_18(void *a, SVECTOR *v) {
    MatRotation(a, v->vx, v->vy, v->vz);
}

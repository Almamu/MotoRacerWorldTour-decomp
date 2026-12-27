#include "common.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/sfx.h"
#include "langimg/scenesound.h"
#include "langimg/bikesound.h"
#include "mulshift.h"
#include "psyq.h"
#include "gte.h"
#include "langimg/replay.h"
#include "cdaudio.h"
#include "match.h"

/* The game's code built with GCC 2.91.66: the replay paths (ReplayPath*, ReplayHist*, ...). One
 * original file (docs/source_files.md): it starts after the bike sounds' static initializer
 * (SfxStaticInit), the old chunk_46's (and chunk_47's) tail. No data of its own.
 * (docs/matching/issue-48-langimg-chunk47.md) */

extern "C" {

struct SinCos47 {
    short m_00;
    short m_02;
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
    u8 m_90[0x54];
    int m_E4;
    u8 m_E8[0x28];
    int m_110; // the speed
    u8 m_114[8];
    Vector3 m_11C;
    int m_128;
    s8 m_12C; // the gear
    s8 m_12D; // last time's
    short m_12E;
    u8 m_130[2];
    short m_132; // the engine's speed
    u8 m_134[0x14];
    s8 m_148;
    s8 m_149;
    s8 m_14A;
    u8 m_14B[0xD];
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
extern SinCos47 gSinCosTable[]; // sines and cosines by angle (4.12)
extern short D_800C8330[], D_800C8340[], D_800C8350[];
int func_80063A30(Mdl47 *r);
void BikeSoundUpdate(BikeSound *s, Bk47 *b);
int func_800B6318(void); // rand
}
/* Was chunk_47 (docs/matching/issue-48-langimg-chunk47.md) */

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
extern int D_800C838C;
extern short D_800D2EC4[];
extern s8 D_800C7F2D;
extern s8 D_800C8388;
#define ENTS47 ((BikeSounds *)&gBikeSoundsSmall)
void SfxStopRace(void);
void SceneSoundSetupAll(void);
void SceneSoundStopAll(void);
void __builtin_delete(void *p);

void SfxStopRace(void);
int func_80070CCC(Ang47 *a, Pos47 *p);
void func_80070D54(Ang47 *a, int *out);
void func_80070C10(Ang47 *a, Pos47 *f, Pos47 *b);
void SfxBikeUpdate(int i, u8 *x, int d);
// The bit stream at an object's 0x08: a bit written or read, then a value
// in one of the widths listed (the list ends 0x20, -1)
void BikeSoundsUpdate(BikeSounds *e, Bk47 *b);
extern s8 D_800C7F2C;
extern s8 D_800C7F2E;

void SfxRestartRace(void);
void SfxBikeSetup(int i);
void SfxBikeReset(int i, void *x);
void func_8006FE5C(int *p);
Elem47 *func_80070D98(List47 *l, int i);
Elem47 *func_80070DB0(List47 *l);
Elem47 *func_80070DD0(List47 *l);
int func_80070DF4(Owner47 *o, int key, Node47 *n);
int func_80070E20(Owner47 *o, int key);
int func_80070E40(List47 *l, int pt, Pos47 *p, int *dist, int step, int f, Elem47 *end, int hi,
                  int lo);
int func_80071BCC(Pos47 p, Elem47 *a, Elem47 *b);
}
/* The file's data (0x800C8450): a word nothing reads. It comes after the bike sounds' vtables,
 * which end their file. */
int D_800C8450 = 0;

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
static inline void Play47(SfxWorld *w, int id) {
    int n = func_80014A98(w, id, 0);

    func_80014368(w, n, 0x7F);
    func_80014B18(w, n);
}
ReplayPath *ReplayPathInit(ReplayPath *o) {
    BitStreamClear(&o->m_stream);
    ReplayPathReset(o, 1);
    o->m_written = 0;
    return o;
}

void ReplayPathDelete(ReplayPath *o, int flags) {
    ReplayPathFree(o);
    BitStreamFree(&o->m_stream);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

void ReplayPathAlloc(ReplayPath *o) {
    BitStream *c = &o->m_stream;

    if (!BitStreamHasBuffer(c)) {
        BitStreamAlloc(c, 0x2800, 0, 0, 0, 0);
    }
}

void ReplayPathFree(ReplayPath *o) {
    BitStream *c = &o->m_stream;

    if (BitStreamHasBuffer(c)) {
        BitStreamFree(c);
    }
}

int ReplayPathHasRoom(ReplayPath *o) {
    return BitStreamLeft(&o->m_stream) < 0x1C;
}

int ReplayPathHasFrames(int *q) {
    return q[1] < q[0] - 1;
}

ReplayPath *ReplayPathCopy(ReplayPath *o, ReplayPath *src) {
    int i;

    if (BitStreamHasBuffer(&o->m_stream) && BitStreamHasBuffer(&src->m_stream)) {
        BitStreamCopy(&o->m_stream, &src->m_stream);
        o->m_written = src->m_written;
        o->m_F0 = src->m_F0;
        for (i = 0; i < 8; i++) {
            o->m_F4[i] = src->m_F4[i];
        }
        ReplayPathRewind(o);
    }
    return o;
}

void func_8006FE5C(int *p) {
    *p = 0;
}

void ReplayPathReset(ReplayPath *o, int a) {
    Vector3 z;
    int i;

    o->m_ticks = 0;
    o->m_read = 0;
    o->m_E4 = 0;
    o->m_E8 = 0;
    o->m_E0 = 0;
    o->m_EC = 0;
    VecZero(&z);
    VecCopy(&o->m_posHist.m_30, &z);
    VecCopyL(&o->m_posHist.m_18, &o->m_posHist.m_30);
    VecZero(&z);
    VecCopy(&o->m_angHist.m_30, &z);
    VecCopyL(&o->m_angHist.m_18, &o->m_angHist.m_30);
    if (a) {
        o->m_F0 = -1;
        for (i = 0; i < 8; i++) {
            o->m_114 = -1;
        }
    }
}

void ReplayPathClear(ReplayPath *o) {
    ReplayPathReset(o, 1);
    o->m_written = 0;
    BitStreamOpen(&o->m_stream, 2);
}

void ReplayPathRewind(ReplayPath *o) {
    ReplayPathReset(o, 0);
    BitStreamOpen(&o->m_stream, 1);
}

/* A frame written: each part a bit (present or not), then its values. */
void ReplayPathWriteFrame(ReplayPath *o, ReplayPathFrame *f) {
    BitStream *s = &o->m_stream;
    int has;

    has = f->m_00 != 0;
    BitStreamWrite(s, 1, has);
    if (has) {
        BitStreamWriteVar(s, f->m_00, 4, 7, 0x20, -1);
    }
    has = (f->m_04.vx | f->m_04.vy | f->m_04.vz | f->m_10.vx | f->m_10.vy | f->m_10.vz) != 0;
    BitStreamWrite(s, 1, has);
    if (has) {
        BitStreamWriteVar(s, f->m_04.vx, 4, 7, 10, 0x20, -1);
        BitStreamWriteVar(s, f->m_04.vy, 4, 7, 10, 0x20, -1);
        BitStreamWriteVar(s, f->m_04.vz, 4, 7, 10, 0x20, -1);
        BitStreamWriteVar(s, f->m_10.vx, 3, 5, 7, 9, 0x20, -1);
        BitStreamWriteVar(s, f->m_10.vy, 3, 5, 7, 9, 0x20, -1);
        BitStreamWriteVar(s, f->m_10.vz, 3, 5, 7, 9, 0x20, -1);
    }
    o->m_written++;
}

/* A frame read back, its absent parts zero. */
void ReplayPathReadFrame(ReplayPath *o, ReplayPathFrame *f) {
    if (BitStreamRead(&o->m_stream, 1)) {
        f->m_00 = BitStreamReadVar(&o->m_stream, 4, 7, 0x20, -1);
    } else {
        f->m_00 = 0;
    }
    if (BitStreamRead(&o->m_stream, 1)) {
        f->m_04.vx = BitStreamReadVar(&o->m_stream, 4, 7, 10, 0x20, -1);
        f->m_04.vy = BitStreamReadVar(&o->m_stream, 4, 7, 10, 0x20, -1);
        f->m_04.vz = BitStreamReadVar(&o->m_stream, 4, 7, 10, 0x20, -1);
        f->m_10.vx = BitStreamReadVar(&o->m_stream, 3, 5, 7, 9, 0x20, -1);
        f->m_10.vy = BitStreamReadVar(&o->m_stream, 3, 5, 7, 9, 0x20, -1);
        f->m_10.vz = BitStreamReadVar(&o->m_stream, 3, 5, 7, 9, 0x20, -1);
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
    o->m_read++;
}

/* The replay's recorder, each tick: every third, the position (scaled) and
 * angle go through their histories and a frame of their changes is written. */
// The position's push is an inline (FromValue47, ReplayHistFromValue's body): its scratch
// vector's address is then built anew at each call, as the original's, and the history's
// address kept in $s2. The frame's address in a pointer local set at the top of the block
// (pf) is kept in $s3 for the write, as the original's. The angle's copy reads the history's
// three words through an inline (lw from &o->m_70, the first folded) as the original.
// The old sum is pinned to the original's $t4 (group D23c): it is live across the angle's
// block move, so the move's scratch registers are $t5-$t7 and a fourth, unused, $s5, which
// the prologue saves, as the original's frame. As a pseudo it took $v1 (or $a2), the
// histories' words shifted a register and the stores came out in another order.
// ReplayHistFromValue, inlined
static inline void FromValue47(ReplayHist *h, Vector3 *v) {
    Vector3 t;

    VecCopyL(&h->m_24, &h->m_30);
    VecCopyL(&h->m_0C, &h->m_18);
    VecCopyL(&h->m_30, v);
    VecSubToV(&t, &h->m_30, &h->m_24);
    VecCopyL(&h->m_18, &t);
    VecSubToV(&t, &h->m_18, &h->m_0C);
    VecCopyL(&h->m_00, &t);
}
void ReplayPathRecord(ReplayPath *o, int dt, Vector3 pos, SVECTOR ang) {
    ReplayPathFrame f;
    Vector3 p;
    SVECTOR a;
    int e;

    if (!BitStreamHasBuffer(&o->m_stream) || ReplayPathHasRoom(o)) {
        return;
    }
    o->m_E8 += dt;
    if (o->m_ticks == 0) {
        ReplayPathFrame *pf = &f;
        register int old asm("$12"); // the original's $t4 (see above)

        p = pos;
        a = ang;
        VecMulFix(&p, 0x32);
        a.vx >>= 4;
        a.vy >>= 4;
        a.vz >>= 4;
        FromValue47(&o->m_posHist, &p);
        {
            Vector3 t;

            t.vx = a.vx;
            t.vy = a.vy;
            t.vz = a.vz;
            ReplayHistFromValue(&o->m_angHist, &t);
        }
        VecCopyL(&f.m_04, &o->m_posHist.m_00);
        {
            SVECTOR sv;

            SVecFromL47(&sv, &o->m_angHist.m_00);
            f.m_10 = sv;
        }
        e = o->m_E8 - o->m_E4;
        old = o->m_E0;
        o->m_DC = old;
        o->m_E0 = e;
        o->m_E4 = o->m_E8;
        f.m_00 = e - old;
        ReplayPathWriteFrame(o, pf);
        o->m_ticks = 3;
    }
    o->m_ticks--;
}

// The last frame read made the one before
static inline void Prev47(ReplayPath *o, Vector3 *pv, Vector3 *cv) {
    o->m_last.m_00 = o->m_frame.m_00;
    VecCopyL(pv, cv);
    o->m_last.m_10 = o->m_frame.m_10;
}

// ReplayHistFromDiff (a history pushed, the sums from the newest change)
static inline void Push47(ReplayHist *h, Vector3 *v) {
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
static inline void PushA47(ReplayHist *h, SVECTOR *a) {
    Vector3 t;

    t.vx = a->vx;
    t.vy = a->vy;
    t.vz = a->vz;
    ReplayHistFromDiff(h, &t);
}

// The angle history's newest as the angle
static inline void GetA47(SVECTOR *a, ReplayHist *h) {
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
int ReplayPathPlay(ReplayPath *o, int dt, Vector3 *pos, SVECTOR *ang) {
    int r = 0;
    Vector3 *pv, *cv;
    SVECTOR *ca;

    if (BitStreamHasBuffer(&o->m_stream) && !ReplayPathHasRoom(o)) {
        o->m_EC += dt;
        while (o->m_E8 < o->m_EC && !ReplayPathHasRoom(o)) {
            int d, e;

            Prev47(o, &o->m_last.m_04, &o->m_frame.m_04);
            ReplayPathReadFrame(o, &o->m_frame);
            Push47(&o->m_posHist, &o->m_frame.m_04);
            PushA47(&o->m_angHist, &o->m_frame.m_10);
            VecCopyL(&o->m_frame.m_04, &o->m_posHist.m_30);
            GetA47(&o->m_frame.m_10, &o->m_angHist);
            VecMulFix(&o->m_frame.m_04, 0x51EB8);
            Shl47(&o->m_frame.m_10);
            if (o->m_read == 1) {
                Prev47(o, &o->m_last.m_04, &o->m_frame.m_04);
            }
            d = o->m_E0;
            e = o->m_frame.m_00 + d;
            o->m_DC = d;
            o->m_E0 = e;
            o->m_E4 = o->m_E8;
            o->m_E8 += e;
        }
        pv = &o->m_last.m_04;
        cv = &o->m_frame.m_04;
        ca = &o->m_frame.m_10;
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
            pa = &o->m_last.m_10;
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

void ReplayHistFromDiff(ReplayHist *h, Vector3 *v) {
    Vector3 t;

    VecCopyL(&h->m_24, &h->m_30);
    VecCopyL(&h->m_0C, &h->m_18);
    VecCopyL(&h->m_00, v);
    VecAddToV(&t, &h->m_00, &h->m_0C);
    VecCopyL(&h->m_18, &t);
    VecAddToV(&t, &h->m_18, &h->m_24);
    VecCopyL(&h->m_30, &t);
}

void ReplayHistFromValue(ReplayHist *h, Vector3 *v) {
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
 * end the point before pt (then the walks' previous point), lo a point not to pass (then -1).
 * Written in the original's block order with gotos; each walk is a for (;;) whose -1 is
 * hoisted into a saved register by -fmove-all-movables. */
int func_80070E40(List47 *l, int pt, Pos47 *p, int *dist, int step, int f, Elem47 *end, int hi,
                  int lo) {
    int r = -1;
    int done = 0;
    int i, j, d;
    Elem47 *cur;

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

            end = cur;
            cur = func_80070D98(l, j);
            *dist = e = func_80070CCC((Ang47 *)cur, p);
            if (e >= 0 && (!f || func_80071BCC(*p, cur, end))) {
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
    for (;;) {
        if (i >= l->m_08) {
            goto out;
        }
        end = cur;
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
        } else if (!f || func_80071BCC(*p, end, cur)) {
            r = i - 1;
            goto c_next;
        }
        *dist = d;
    c_next:
        i++;
        if (done) {
            goto fail;
        }
        if (r != -1) {
            goto out;
        }
    }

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
    for (;;) {
        if (i >= l->m_08) {
            goto out;
        }
        end = cur;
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
        } else if (!f || func_80071BCC(*p, end, cur)) {
            r = i - 1;
            goto d_next;
        }
        *dist = d;
    d_next:
        i++;
        if (done) {
            goto fail;
        }
        if (r != -1) {
            goto out;
        }
    }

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
    for (;;) {
        if (i < 0) {
            goto out;
        }
        end = cur;
        if (i == lo) {
            done = 1;
            goto e_next;
        }
        cur = func_80070D98(l, i);
        d = func_80070CCC((Ang47 *)cur, p);
        if (d < 0 && (!f || func_80071BCC(*p, cur, end))) {
            r = i + 1;
            *dist = d;
            goto e_next;
        }
        *dist = d;
    e_next:
        i--;
        if (r != -1) {
            break;
        }
    }
out:
    if (done) {
    fail:
        r = -1;
    }
    return r;
}

#include "common.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/canim.h"
#include "mulshift.h"
#include "langimg/cobjet.h"
#include "match.h"
#include "psyq.h"
#include "langimg/ui.h"
#include "langimg/screen.h"
#include "langimg/display.h"
#include "stdarg.h"
#include "gte.h"
#include "langimg/vtable.h"

/* The scene's animations (canim.h): CanimBase and its keys, CanimMove, CanimMoveCamera,
 * CanimSide and CanimVertex. One original file (docs/source_files.md): the old chunk_49b,
 * chunk_50 and chunk_51's head, up to PosFromVec_51, an inline's copy GCC wrote after
 * everything else; its data is the classes' vtables, its .sbss the clocks. Each part
 * matches with chunk_50's flags (-fmove-all-movables).
 * (docs/matching/issue-50-langimg-chunk49.md) */

extern "C" {
int abs(int x);
}

// CobjetLink's list (cobjet.h's, as this part reads it)
struct Node49 {
    Node49 *m_00;
};
void CobjetLinkDtor49(Node49 *l, int f) asm("_._10CobjetLink");

// The clocks (canim.h; uninitialized: this file's .sbss, docs/data_map.md ".bss")
int gCanimStepNow, gCanimStepRun, gCanimStepGame, D_800CB87C;
int gCanimTimeNow, gCanimTimeRun, gCanimTimeGame;

CanimKey *CanimKeyInit(CanimKey *k) {
    k->m_next = 0;
    k->m_prev = 0;
    k->m_last = 1;
    k->m_time[0] = -1;
    k->m_time[1] = -1;
    return k;
}

CanimBase *CanimBaseInit(CanimBase *o) {
    CANIM_VTABLE(o) = &gCanimBaseVtable;
    o->m_play = 1;
    o->m_order = 1;
    o->m_keys = 0;
    o->m_bits.m_dir = 1;
    o->m_duration = 0;
    o->m_startTime = 0;
    o->m_key = 0;
    o->m_nextKey = 0;
    o->m_lastTime = 0;
    o->m_progress = 0;
    o->m_endKey = 0;
    o->m_1C = 0;
    o->m_bits.m_hold = 0;
    o->m_bits.m_16 = 0;
    o->m_bits.m_clock = 0;
    return o;
}

void CanimBaseDelete(CanimBase *o, int f) {
    CanimKey *n;
    CanimKey *first;

    CANIM_VTABLE(o) = &gCanimBaseVtable;
    n = o->m_keys;
    first = n;
    if (n) {
        do {
            CanimKey *next = n->m_next;

            if (n) {
                delete n;
            }
            n = next;
        } while (n != first);
    }
    if (o->m_1C) {
        delete[] o->m_1C;
        o->m_1C = 0;
    }
    o->m_keys = 0;
    if (f & 1) {
        operator delete(o); // not delete: through the virtual destructor
    }
}

void CanimClocksUpdate(void) {
    gCanimTimeNow = gTimerNow.m_t;
    gCanimTimeRun = gTimerRunTime;
    gCanimStepRun = gCanimStepNow = gTimerElapsed;
}

void CanimGameClockUpdate(void) {
    gCanimTimeGame = gTimerGameTime;
    gCanimStepGame = gTimerFrameMs;
}

CanimKey *CanimBaseNewKey(void) {
    return 0;
}

void CanimBaseStart(CanimBase *o, int dflt, int dir, int e, int sub) {
    CanimKey *l;
    int v;

    o->m_startTime = (&gCanimTimeNow)[o->m_bits.m_clock];
    if (sub != -1) {
        o->m_startTime -= sub;
    }
    if (dir) {
        o->m_bits.m_dir = dir;
    }
    l = CanimNextKey(o);
    o->m_nextKey = l;
    v = -1;
    if (l) {
        v = l->m_time[((u32)o->m_flags >> 3) & 1];
    }
    if (v >= 0) {
        o->m_duration = v;
    } else {
        o->m_duration = dflt;
    }
    o->m_bits.m_snap = e;
}

/* The current key set n keys in from the start (or, going backwards, from
 * the end of the first run of keys), then stepped while the time *t covers
 * each key's time. */
void CanimSeek(CanimBase *o, int dir, int *t, int n) {
    if (dir) {
        o->m_bits.m_dir = dir;
    }
    if (o->m_bits.m_dir >= 0) {
        CanimKey *p = o->m_keys;

        int k = n;

        if (p && k > 0) {
            do {
                p = p->m_next;
            } while (--k);
        }
        o->m_key = p;
    } else {
        CanimKey *h = o->m_keys;
        CanimKey *p = h;
        int c = 0;

        if (h && !h->m_last) {
            do {
                p = p->m_next;
                c++;
            } while (!p->m_last);
        }
        c++;
        if (c > 0) {
            int m = n + 1;
            int k = c - m;
            CanimKey *r;

            r = h;
            if (r && k > 0) {
                do {
                    r = r->m_next;
                } while (--k);
            }
            o->m_key = r;
        }
    }
    if (t) {
        int go = 1;

        while (go) {
            CanimKey *x;
            int d;

            if (*t <= 0) {
                break;
            }
            x = CanimNextKey(o);
            d = x->m_time[((u32)o->m_flags >> 3) & 1];
            if (d >= 0 && d < *t) {
                *t -= d;
                o->m_key = x;
            } else {
                go = 0;
            }
        }
    }
}

/* The key |direction| steps along, the direction chosen first by the order. */
CanimKey *CanimNextKey(CanimBase *o) {
    int w = o->m_flags; // the flags word, kept for the flip
    int n = abs(o->m_bits.m_dir);
    int mode = o->m_order;
    CanimKey *r;
    r = 0;

    switch (mode) {
    case 1:
        break;
    case 2: {
        CanimKey *c = o->m_key;

        if ((c->m_last && o->m_bits.m_dir > 0) || (c->m_prev->m_last && o->m_bits.m_dir < 0)) {
            // the direction flipped in the word read first: as a bit-field store, GCC
            // copies the word into another register in both branches to it
            o->m_flags = (w & ~0xF) | (-o->m_bits.m_dir & 0xF);
        }
        break;
    }
    case 3:
        n = Rand(5) & 0xF;
        o->m_bits.m_dir = (Rand(5) & 2) - 1;
        break;
    }
    if (n) {
        r = o->m_key;
        if (o->m_bits.m_dir > 0) {
            CanimKey *l = r;
            do {
                r = l->m_next;
            } while (--n);
        } else if (o->m_bits.m_dir < 0) {
            CanimKey *l = r;
            do {
                r = l->m_prev;
            } while (--n);
        }
    }
    return r;
}

/* CobjetLink's destructor: its list walked (its elements' destructors are empty). */
void CobjetLinkDtor49(Node49 *l, int f) {
    Node49 *p = l;

    if (p) {
        do {
            p = p->m_00;
        } while (p);
    }
    if (f & 1) {
        operator delete(l);
    }
}

/* An animation stepped along its keys by its clock: when the step's time is over, on to the
 * next key (snapped to the run's start at its end, in order 1), started again through its
 * vtable, the progress in 16.16; again while it's past the end. 1 while it runs. */
/* The 1 compared with m_order is a user variable set before the test of f (loop.c then
 * leaves it in the loop, set again in the test's delay slot), the duration is in t
 * (read again after the calls, its one register the division's), and the direction is
 * read in the test at each use (as a local it took a copy and other registers). */
int CanimBaseUpdate(CanimBase *o) {
    int now = (&gCanimTimeNow)[o->m_bits.m_clock];
    int called = 0;
    int again;
    int r;

    do {
        r = 0;
        again = 0;
        o->m_endKey = 0;
        if (o->m_key && o->m_nextKey) {
            CanimKey *n = o->m_nextKey;
            int f = 0;
            int el;
            int t;

            if ((o->m_bits.m_dir > 0 && n->m_last) || (o->m_bits.m_dir < 0 && n->m_prev->m_last)) {
                f = 1;
            }
            el = now - o->m_startTime;
            t = o->m_duration;
            if (el >= t || t <= 0) {
                int rest = el - t;
                int one;

                o->m_key = o->m_nextKey;
                one = 1;
                if (f && o->m_order == one) {
                    CanimSeek(o, 0, &rest, 0);
                    o->ApplyKey();
                }
                if (o->m_play == 2 || (o->m_play == 1 && !f)) {
                    o->Start(o->m_duration, 0, called, rest);
                } else {
                    o->m_endKey = o->m_nextKey;
                    o->m_nextKey = 0;
                }
                t = o->m_duration;
                if (t <= 0) {
                    goto done;
                }
            }
            o->m_progress = ((now - o->m_startTime) << 16) / t;
        done:
            o->m_lastTime = now;
            r = o->m_nextKey || o->m_endKey;
            if (o->m_progress > 0x10000) {
                if (o->m_nextKey) {
                    again = 1;
                } else if (o->m_endKey) {
                    again = 0;
                    o->m_progress = 0x10000;
                }
            }
        }
        called = 1;
    } while (again);
    return r;
}

void CanimBaseKeepState(void) {
}

void CanimBaseApplyKey(void) {
}

CanimMoveKey *CanimMoveKeyInit(CanimMoveKey *k) {
    CanimKeyInit(k);
    k->m_bits.m_moves = 1;
    k->m_bits.m_turns = 1;
    return k;
}

void CanimMoveDelete(CanimMove *o, int f) {
    CANIM_VTABLE(o) = &gCanimMoveVtable;
    CanimBaseDelete(o, f);
}

static inline void VecCopyL49(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// Whether two angles differ
static inline int AngNe49(SVECTOR *a, SVECTOR *b) {
    int r = 0;

    if (a->vx != b->vx || a->vy != b->vy || a->vz != b->vz) {
        r = 1;
    }
    return r;
}

/* The step started: snapped to its key or its state kept, the base's start, then whether the
 * next key moves and turns it, and the curve's tangents for a key of kind 1. */
void CanimMoveStart(CanimMove *o, int dflt, int dir, int e, int sub) {
    CanimMoveKey *k;

    if (o->m_key) {
        // A call in each branch (GCC merges their tails): one call through a chosen offset and
        // function put them in $v1 and $v0, not $a0 and $v1
        if (e) {
            o->ApplyKey();
        } else {
            o->KeepState();
        }
    }
    CanimBaseStart(o, dflt, dir, e, sub);
    k = (CanimMoveKey *)o->m_nextKey;
    if (k) {
        CanimMoveKey *p;
        Vector3 a, b;
        SVECTOR u, t;
        int f, g;

        t = *k->m_ang;
        p = (CanimMoveKey *)o->m_key;
        CanimAngleNear(&o->m_ang.vx, t.vx);
        CanimAngleNear(&o->m_ang.vy, t.vy);
        CanimAngleNear(&o->m_ang.vz, t.vz);
        o->m_lastAng = o->m_ang;
        VecCopyL49(&a, p->m_pos);
        VecCopyL49(&b, k->m_pos);
        f = 0;
        if (e || VecNotEqual(&o->m_lastPos, &b)) {
            f = 1;
        }
        k->m_bits.m_moves = f;
        if (!o->m_facePath) {
            u = *p->m_ang;
            t = *k->m_ang;
        }
        g = 0;
        if (e || o->m_facePath || AngNe49(&o->m_lastAng, &t)) {
            g = 1;
        }
        k->m_bits.m_turns = g;
        if (k->m_bits.m_kind == 1) {
            CanimMoveTangents(o);
            if (!o->m_facePath) {
                CanimMoveAngleTangents(o);
            }
        }
    }
}

// What the moved object drives (gCobjetAnimated): its flags, its matrix
struct Drv49 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x2C];
    MATRIX *m_34;
};
extern "C" {
extern Drv49 *gCobjetAnimated49 asm("gCobjetAnimated");
void CobjetAnglesCache49(Drv49 *o, SVECTOR *a) asm("CobjetAnglesCache");
void CobjetSetRotationXZY49(Drv49 *o, SVECTOR *a, Vector3 *p) asm("CobjetSetRotationXZY");
void CobjetSetRotationXYZ49(Drv49 *o, SVECTOR *a, Vector3 *p) asm("CobjetSetRotationXYZ");
}

// The position copied out with its first word read through the object and the other two through
// the pointer to it. The original's GCSE knew the pointer (pinned to $s2 here, so GCSE no longer
// tracks it) was &o->m_pos at every later copy, and folded only the word at offset 0 into
// 0x44($s0).
static inline void VecCopyO49(Vector3 *d, CanimMove *o, Vector3 *s) {
    int x = o->m_pos.vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// The same into a matrix's translation.
static inline void SetTransO49(MATRIX *m, CanimMove *o, Vector3 *v) {
    int x = o->m_pos.vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

/* The object moved along its keys: to the next key's position and angles at once (or with no
 * time), or eased towards them (along a curve for a key of kind 1); then what it drives at
 * gCobjetAnimated given its matrix, or its angles and position. 1 if it moved. */
int CanimMoveUpdate(CanimMove *o) {
    int r = 0;
    // &o->m_pos, pinned to the original's $s2: as a pseudo it outranks the object for $s0
    register Vector3 *q asm("$18");
    MATRIX m;
    Vector3 was, now;
    Vector3 p0, p1;
    SVECTOR a0, a1;
    Vector3 pos;
    SVECTOR ang;
    int unused[10]; // the frame's 0x28 bytes above the locals

    if (CanimBaseUpdate(o)) {
        CanimMoveKey *a;
        CanimMoveKey *b;

        o->m_moveBits.m_matSet = 0;
        o->m_moveBits.m_moved = 0;
        o->m_turnBits.m_turned = 0;
        a = (CanimMoveKey *)o->m_nextKey;
        b = (CanimMoveKey *)o->m_endKey;
        // With no keys, straight out: the original's branch goes to the exit (r in its delay
        // slot), past the r && gCobjetAnimated test (CSE threaded it with r known to be 0)
        if (!a && !b) {
            goto out;
        }
        {
            CanimMoveKey *n = (CanimMoveKey *)o->m_key;
            CanimMoveKey *k = a;
            int alone = 0;

            if (!k) {
                alone = 1;
                k = b;
            }
            VecCopyL49(&p0, n->m_pos);
            VecCopyL49(&p1, k->m_pos);
            if (!o->m_facePath) {
                a0 = *n->m_ang;
                a1 = *k->m_ang;
            }
            if (o->m_duration <= 0 || alone) {
                o->m_moveBits.m_moved = 1;
                q = &o->m_pos;
                VecCopyL49(q, &p1);
                o->m_turnBits.m_turned = 1;
                o->m_ang = a1;
                r = 1;
            } else {
                if ((u32)o->m_progress > 0x10000) {
                    o->m_progress = 0x10000;
                }
                q = &o->m_pos;
                VecCopyL49(&was, q);
                r = 1;
                // The copy the original reads the new position through ($s1, set in the curve
                // test's delay slot)
                Vector3 *w = q;
                {
                    int curve = k->m_bits.m_kind == 1;

                    if (curve) {
                        CanimMoveCurve(o, &p0, &p1, &a0, &a1, k);
                    } else {
                        CanimMoveLine(o, &p1, &a1);
                    }
                }
                VecCopyO49(&now, o, w);
                if (o->m_facePath) {
                    CanimMoveFacePath(o, &m, &was, &now);
                }
            }
        }
        if (r && gCobjetAnimated49) {
            int mat = o->m_moveBits.m_matSet;

            if (mat) {
                gCobjetAnimated49->m_04 |= 0x200;
                SetTransO49(&m, o, q);
                *gCobjetAnimated49->m_34 = m;
            } else if (gCobjetAnimated49->m_34) {
                VecCopyO49(&pos, o, q);
                ang = o->m_ang;
                CobjetAnglesCache49(gCobjetAnimated49, &ang);
                if (gCobjetAnimated49->m_04 & 0x8000) {
                    CobjetSetRotationXZY49(gCobjetAnimated49, &ang, &pos);
                } else {
                    CobjetSetRotationXYZ49(gCobjetAnimated49, &ang, &pos);
                }
                // The moved flag in a local: the original extracts it (sll, sra) where the test
                // alone folds into an andi
                int ps = o->m_moveBits.m_moved;

                // The angles' 24 bits tested shifted to the top (sll 8, as the original): the
                // bit-field's test (signed or not, or read into a local) is an and with 0xFFFFFF
                if (ps || o->m_turnFlags << 8) {
                    gCobjetAnimated49->m_04 |= 0x200;
                }
            }
        }
    }
out:
    return r;
}

/* Was chunk_50 (docs/matching/issue-51-langimg-chunk50.md) */

// The model's primitives CanimSide sets (cobjet.h's gModels' items, as this part reads them)
// A primitive of the model (28 bytes)
struct Prim50 {
    u8 m_00[8];
    union {
        u32 *m_08;
        u8 m_08c[4]; // as a colour
    };
    u8 m_0C, m_0D;
    short m_0E;
    u8 m_10, m_11;
    short m_12;
    u8 m_14, m_15, m_16, m_17;
    u32 m_18; // flags: 0x18000000, the count; 0x20004
};
struct Shape50 {
    u8 m_00[0x1C];
    Prim50 *m_1C;
};
struct Mdl50 {
    u8 m_00[4];
    Shape50 *m_04;
};

extern "C" {
void func_80015E04(Prim50 *p);
}

// A model's primitives
#define PRIMS50(m) (((Mdl50 *)(m))->m_04->m_1C)

static inline void Halve50(SVECTOR *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    v->vx = x >> 1;
    v->vy = y >> 1;
    v->vz = z >> 1;
}

static inline void VecCopyL50(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

CanimMoveKey *CanimMoveNewKey(void) {
    return CanimMoveKeyInit((CanimMoveKey *)operator new(0x20));
}

/* A matrix looking from a to b (or along the way it last moved). */
void CanimMoveFacePath(CanimMove *o, MATRIX *out, Vector3 *a, Vector3 *b) {
    Vector3 z;
    Vector3 d;
    Vector3 *pz = &z;
    Vector3 *pd = &d;

    pz->vx = 0;
    pz->vy = 0;
    pz->vz = 0;
    VecSubTo(pd, b, a);
    if (VecEqual(pd, pz)) {
        VecCopyL50(&d, &o->m_dir);
    }
    if (!VecEqual(pd, pz)) {
        MATRIX m;

        MatLookAt(&m, pz, pd);
        *out = m;
        o->m_moveFlags = (o->m_moveFlags & ~0xF00) | 0x100;
    }
    VecCopyL50(&o->m_dir, &d);
}

// The angles' helpers, written as chunk_68's SVecAdd (each component read into an int first)
static inline int SVecNe50(SVECTOR *a, SVECTOR *b) {
    return a->vx != b->vx || a->vy != b->vy || a->vz != b->vz;
}
static inline SVECTOR *SVecSub50(SVECTOR *v, SVECTOR *a) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    x -= a->vx;
    y -= a->vy;
    z -= a->vz;
    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}
static inline SVECTOR *SVecAdd50(SVECTOR *v, SVECTOR *a) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    x += a->vx;
    y += a->vy;
    z += a->vz;
    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}
static inline SVECTOR *SVecAddTo50(SVECTOR *d, SVECTOR *a, SVECTOR *b) {
    int x = a->vx;
    int y = a->vy;
    int z = a->vz;

    x += b->vx;
    y += b->vy;
    z += b->vz;
    d->vx = x;
    d->vy = y;
    d->vz = z;
    return d;
}
/* Its position m_progress of the way from the step's start to v, and the same for its angles
 * to a (m_moveFlags and m_turnFlags marked). */
void CanimMoveLine(CanimMove *o, Vector3 *v, SVECTOR *a) {
    if (VecNotEqual(v, &o->m_lastPos)) {
        Vector3 d;
        Vector3 p;
        Vector3 q;

        d = o->m_lastPos;
        VecSub(v, &d);
        {
            int k = o->m_progress;

            p.vx = MULSHIFT(k, v->vx, 16);
            p.vy = MULSHIFT(k, v->vy, 16);
            p.vz = MULSHIFT(k, v->vz, 16);
        }
        VecAddTo(&q, &o->m_lastPos, &p);
        VecCopyL50(&o->m_pos, &q);
        VecAdd(v, &d);
        o->m_moveFlags = (o->m_moveFlags & 0xFFFF0FFF) | 0x1000;
    }
    if (!o->m_facePath) {
        if (SVecNe50(a, &o->m_lastAng)) {
            SVECTOR t;
            SVECTOR r;
            SVECTOR u;

            t = o->m_lastAng;
            SVecSub50(a, &t);
            {
                int k = o->m_progress;
                short x, y, z;

                x = MULSHIFT(k, (int)a->vx, 16);
                r.vx = x;
                y = MULSHIFT(k, (int)a->vy, 16);
                r.vy = y;
                z = MULSHIFT(k, (int)a->vz, 16);
                r.vz = z;
            }
            SVecAddTo50(&u, &o->m_lastAng, &r);
            o->m_ang = u;
            SVecAdd50(a, &t);
            o->m_turnFlags = (o->m_turnFlags & 0xFF000000) | 1;
        }
    }
}

/* The curve's tangents at the step's two ends: half the differences of the keys around them. */
void CanimMoveTangents(CanimMove *o) {
    CanimMoveKey *a = (CanimMoveKey *)o->m_key;
    CanimMoveKey *b = (CanimMoveKey *)o->m_nextKey;
    CanimMoveKey *c = (CanimMoveKey *)b->m_next;
    Vector3 p0;
    Vector3 p1;
    Vector3 p2;
    Vector3 p3;
    Vector3 t;

    VecCopyL50(&p0, ((CanimMoveKey *)a->m_prev)->m_pos);
    VecCopyL50(&p1, a->m_pos);
    VecCopyL50(&p2, b->m_pos);
    VecCopyL50(&p3, c->m_pos);
    VecSubTo(&t, &p2, &p0);
    VecCopyL50(&o->m_tan0, &t);
    VecSubTo(&t, &p3, &p1);
    VecCopyL50(&o->m_tan1, &t);
    VecShr(&o->m_tan0, 1);
    VecShr(&o->m_tan1, 1);
}

/* The same for its angles (the differences in ints, read into them first, so the halves are
 * read as signed). */
void CanimMoveAngleTangents(CanimMove *o) {
    CanimMoveKey *p = (CanimMoveKey *)o->m_key;
    CanimMoveKey *q = (CanimMoveKey *)o->m_nextKey;
    CanimMoveKey *pp = (CanimMoveKey *)p->m_prev;
    CanimMoveKey *qn = (CanimMoveKey *)q->m_next;
    SVECTOR a, b, c, d, t;

    a = *pp->m_ang;
    b = *p->m_ang;
    c = *q->m_ang;
    d = *qn->m_ang;
    {
        int x1 = c.vx;
        int y1 = c.vy;
        int z1 = c.vz;
        int x2 = d.vx;
        int y2 = d.vy;
        int z2 = d.vz;

        x1 -= a.vx;
        y1 -= a.vy;
        z1 -= a.vz;
        x2 -= b.vx;
        y2 -= b.vy;
        z2 -= b.vz;
        t.vx = x1;
        t.vy = y1;
        t.vz = z1;
        o->m_angTan0 = t;
        t.vx = x2;
        t.vy = y2;
        t.vz = z2;
        o->m_angTan1 = t;
    }
    Halve50(&o->m_angTan0);
    Halve50(&o->m_angTan1);
}

/* Its position and angles on the curve from p0 to p1 (and a0 to a1), m_progress of the way
 * along: the cubic Hermite blend of the ends and the directions at them (27-bit fractions). */
void CanimMoveCurve(CanimMove *o, Vector3 *p0, Vector3 *p1, SVECTOR *a0, SVECTOR *a1,
                    CanimMoveKey *k) {
    CanimMoveKey *na = (CanimMoveKey *)o->m_key->m_prev;
    CanimMoveKey *nb;
    Vector3 pa;
    Vector3 pb;
    SVECTOR sa;
    SVECTOR sb;
    int h00, h01, h10, h11;

    VecCopyL50(&pa, na->m_pos);
    nb = (CanimMoveKey *)k->m_next;
    {
        // Read into ints, not a struct copy: the copy's temporaries took saved registers.
        Vector3 *s = nb->m_pos;
        int x = s->vx;
        int y = s->vy;
        int z = s->vz;
        pb.vx = x;
        pb.vy = y;
        pb.vz = z;
    }
    sa = *na->m_ang;
    sb = *nb->m_ang;
    {
        int u = o->m_progress << 11;
        int tt = MULSHIFT(o->m_progress, o->m_progress, 2);
        int ttt = MULSHIFT(o->m_progress, tt, 19);

        tt >>= 3;
        h00 = ttt * 2 - tt * 3 + 0x8000000;
        h01 = tt * 3 - ttt * 2;
        h10 = ttt - tt * 2 + u;
        h11 = ttt - tt;
    }
    {
        Vector3 r;
        Vector3 a, b, c, d;
        Vector3 s3, s2, s1;

        a.vx = MULSHIFT(p0->vx, h00, 27);
        a.vy = MULSHIFT(p0->vy, h00, 27);
        a.vz = MULSHIFT(p0->vz, h00, 27);
        b.vx = MULSHIFT(p1->vx, h01, 27);
        b.vy = MULSHIFT(p1->vy, h01, 27);
        b.vz = MULSHIFT(p1->vz, h01, 27);
        c.vx = MULSHIFT(o->m_tan0.vx, h10, 27);
        c.vy = MULSHIFT(o->m_tan0.vy, h10, 27);
        c.vz = MULSHIFT(o->m_tan0.vz, h10, 27);
        d.vx = MULSHIFT(o->m_tan1.vx, h11, 27);
        d.vy = MULSHIFT(o->m_tan1.vy, h11, 27);
        d.vz = MULSHIFT(o->m_tan1.vz, h11, 27);
        // The sums' addresses in locals (p2 before the first call, in $s0; p1 and p3 spilled), and
        // r copied as ints after them, so the position's copy reuses its loads.
        Vector3 *p1 = &s1;
        Vector3 *p3 = &s3;
        Vector3 *p2 = &s2;
        VecAddTo(p1, &a, &b);
        VecAddTo(p2, p1, &c);
        VecAddTo(p3, p2, &d);
        VecCopyL50(&r, &s3);
        VecCopyL50(&o->m_pos, &s3);
    }
    o->m_moveFlags = (o->m_moveFlags & 0xFFFF0FFF) | 0x1000;
    if (!o->m_facePath) {
        SVECTOR r;
        SVECTOR a, b, c, d;
        SVECTOR s3, s2, s1;

        a.vx = MULSHIFT((int)a0->vx, h00, 27);
        a.vy = MULSHIFT((int)a0->vy, h00, 27);
        a.vz = MULSHIFT((int)a0->vz, h00, 27);
        b.vx = MULSHIFT((int)a1->vx, h01, 27);
        b.vy = MULSHIFT((int)a1->vy, h01, 27);
        b.vz = MULSHIFT((int)a1->vz, h01, 27);
        c.vx = MULSHIFT((int)o->m_angTan0.vx, h10, 27);
        c.vy = MULSHIFT((int)o->m_angTan0.vy, h10, 27);
        c.vz = MULSHIFT((int)o->m_angTan0.vz, h10, 27);
        d.vx = MULSHIFT((int)o->m_angTan1.vx, h11, 27);
        d.vy = MULSHIFT((int)o->m_angTan1.vy, h11, 27);
        d.vz = MULSHIFT((int)o->m_angTan1.vz, h11, 27);
        SVecAddTo50(&s1, &a, &b);
        SVecAddTo50(&s2, &s1, &c);
        SVecAddTo50(&s3, &s2, &d);
        r = s3;
        o->m_ang = r;
        o->m_turnFlags = (o->m_turnFlags & 0xFF000000) | 1;
    }
}

/* At its key at once: its position and angles, then kept as the step's start. */
void CanimMoveApplyKey(CanimMove *o) {
    CanimMoveKey *src = (CanimMoveKey *)o->m_key;

    if (src) {
        VecCopyL50(&o->m_pos, src->m_pos);
        o->m_ang = *src->m_ang;
        o->KeepState();
    }
}

/* The current position and angles kept as the step's start. */
void CanimMoveKeepState(CanimMove *o) {
    VecCopyL50(&o->m_lastPos, &o->m_pos);
    o->m_lastAng = o->m_ang;
}

CanimMoveCamera *CanimMoveCameraInit(CanimMoveCamera *o) {
    CanimBaseInit(o);
    CANIM_VTABLE(o) = &gCanimMoveVtable;
    o->m_facePath = 0;
    CANIM_VTABLE(o) = &gCanimMoveCameraVtable;
    o->m_id = 4;
    o->m_target = -1;
    return o;
}

/* Its target given to the camera it drives (an object with flag 0x8000), then moved. */
int CanimMoveCameraUpdate(CanimMoveCamera *o) {
    CobjetCameraMotion *p = (CobjetCameraMotion *)gCobjetAnimated;

    if (p->m_flags & 0x8000) {
        p->m_target = o->m_target;
    }
    return CanimMoveUpdate(o);
}

/* An angle brought within half a turn of b (in 4096ths). */
void CanimAngleNear(short *a, short b) {
    // The loop through a copy of the pointer keeps the angle in $a2 and the test after it reads
    // that register; the limit in a variable gives its addiu and slt (with a alone GCC reloads
    // the angle after the loop, and compares with slti)
    int h = 0x800;
    short *p = a;

    while (b < *p) {
        *p -= 0x1000;
    }
    if (h < b - *a) {
        *a += 0x1000;
    }
}

void CanimMoveCameraDelete(CanimMoveCamera *o, int f) {
    CanimMoveDelete(o, f);
}

CanimSideKey *CanimSideKeyInit(CanimSideKey *k) {
    CanimKeyInit(k);
    k->m_polys = 0;
    return k;
}

CanimSide *CanimSideInit(CanimSide *o) {
    CanimBaseInit(o);
    CANIM_VTABLE(o) = &gCanimSideVtable;
    o->m_id = 1;
    o->m_model = -1;
    o->m_keys = 0;
    o->m_prims = 0;
    return o;
}

void CanimSideDelete(CanimSide *o, int f) {
    CANIM_VTABLE(o) = &gCanimSideVtable;
    if (o->m_prims) {
        delete[] o->m_prims;
        o->m_prims = 0;
    }
    CanimBaseDelete(o, f);
}

/* The step started: with a key, snapped to it, or its polygons' texture pages and CLUTs set
 * from the key's and their state kept; then the base's start. */
void CanimSideStart(CanimSide *o, int a, int b, int c, int d) {
    if (o->m_key) {
        if (c) {
            o->ApplyKey();
        } else {
            int i = o->m_count - 1;
            CanimPoly *poly = &o->m_polys[i];
            int *idx = &o->m_prims[i];
            u32 *c0 = poly->m_rgb;
            Prim50 *prims = PRIMS50(gModels->m_items[o->m_model]);
            CanimPoly *src = &((CanimSideKey *)o->m_key)->m_polys[i];

            do {
                Prim50 *p = &prims[*idx];
                int k;

                p->m_12 = src->m_tpage;
                p->m_0E = src->m_clut;
                func_80015E04(p);
                if ((p->m_18 & 0x20004) == 0x20000) {
                    *c0 &= 0xFF000000;
                    *c0 |= (u32)p->m_08 & 0xFFFFFF;
                }
                k = (p->m_18 & 0x18000000) >> 27;
                do {
                    u8 *ca, *cb;

                    if ((p->m_18 & 0x20004) == 0x20004) {
                        ((u32 *)poly)[k + 2] &= 0xFF000000;
                        ((u32 *)poly)[k + 2] |= p->m_08[k] & 0xFFFFFF;
                    }
                    cb = &poly->m_u[k];
                    ca = cb;
                    cb += 4;
                    switch (k) {
                    case 0:
                        *ca = p->m_0C;
                        *cb = p->m_0D;
                        break;
                    case 1:
                        *ca = p->m_10;
                        *cb = p->m_11;
                        break;
                    case 2:
                        *ca = p->m_14;
                        *cb = p->m_15;
                        break;
                    case 3:
                        *ca = p->m_16;
                        *cb = p->m_17;
                        break;
                    }
                } while (--k >= 0);
                src--;
                c0 -= 9;
                poly--;
                idx--;
            } while (--i >= 0);
        }
    }
    CanimBaseStart(o, a, b, c, d);
}

void CanimSideApplyKey(CanimSide *o) {
    if (o->m_key) {
        int i = o->m_count - 1;
        CanimPoly *dst = &o->m_polys[i];
        CanimPoly *poly = &((CanimSideKey *)o->m_key)->m_polys[i];
        Prim50 *prims = PRIMS50(gModels->m_items[o->m_model]);
        int *idx = &o->m_prims[i];

        do {
            Prim50 *p;
            u32 f;
            int k;

            *dst = *poly;
            p = &prims[*idx];
            f = p->m_18;
            if ((f & 0x20004) == 0x20000) {
                p->m_08 = (u32 *)((u32)p->m_08 & 0xFF000000);
                p->m_08 = (u32 *)((u32)p->m_08 | (poly->m_rgb[0] & 0xFFFFFF));
            }
            k = (f & 0x18000000) >> 27;
            do {
                u8 a, b;

                if ((p->m_18 & 0x20004) == 0x20004) {
                    p->m_08[k] &= 0xFF000000;
                    p->m_08[k] |= ((u32 *)poly)[k + 2] & 0xFFFFFF;
                }
                a = poly->m_u[k];
                b = poly->m_v[k];
                switch (k) {
                case 0:
                    p->m_0C = a;
                    p->m_0D = b;
                    break;
                case 1:
                    p->m_10 = a;
                    p->m_11 = b;
                    break;
                case 2:
                    p->m_14 = a;
                    p->m_15 = b;
                    break;
                case 3:
                    p->m_16 = a;
                    p->m_17 = b;
                    break;
                }
            } while (--k >= 0);
            dst--;
            poly--;
            idx--;
        } while (--i >= 0);
    }
}

/* Its polygons given its model's primitives' colours and UVs (CanimSideSetPrims the other
 * way round): the step's start kept. */
void CanimSideKeepState(CanimSide *o) {
    int i = o->m_count - 1;
    CanimPoly *poly = &o->m_polys[i];
    Prim50 *prims = PRIMS50(gModels->m_items[o->m_model]);
    int *idx = &o->m_prims[i];
    u32 *c0 = poly->m_rgb;

    do {
        Prim50 *p = &prims[*idx];
        int k;

        if ((p->m_18 & 0x20004) == 0x20000) {
            *c0 &= 0xFF000000;
            *c0 |= (u32)p->m_08 & 0xFFFFFF;
        }
        k = (p->m_18 & 0x18000000) >> 27;
        do {
            u8 *ca, *cb;

            if ((p->m_18 & 0x20004) == 0x20004) {
                ((u32 *)poly)[k + 2] &= 0xFF000000;
                ((u32 *)poly)[k + 2] |= p->m_08[k] & 0xFFFFFF;
            }
            // k + poly, then + 4: the original adds the index first (poly->m_v + k gives poly + k
            // shared with ca, then + 4 in another order).
            cb = &((u8 *)k)[(int)poly];
            cb += 4;
            ca = &poly->m_u[k];
            switch (k) {
            case 0:
                *cb = p->m_0C;
                *ca = p->m_0D;
                break;
            case 1:
                *cb = p->m_10;
                *ca = p->m_11;
                break;
            case 2:
                *cb = p->m_14;
                *ca = p->m_15;
                break;
            case 3:
                *cb = p->m_16;
                *ca = p->m_17;
                break;
            }
        } while (--k >= 0);
        c0 -= 9;
        poly--;
        idx--;
    } while (--i >= 0);
}

/* The model's primitives given the key's polygons' colours and UVs. */
int CanimSideSetPrims(CanimSide *o, CanimSideKey *s, int *m) {
    int i = o->m_count - 1;
    CanimPoly *a = &s->m_polys[i];
    int *idx = &o->m_prims[i];
    Prim50 *prims = PRIMS50(m);

    do {
        Prim50 *p = &prims[*idx];
        int k;

        if ((p->m_18 & 0x20004) == 0x20000) {
            *(u32 *)&p->m_08 &= 0xFF000000;
            *(u32 *)&p->m_08 |= a->m_rgb[0] & 0xFFFFFF;
        }
        k = (p->m_18 & 0x18000000) >> 27;
        do {
            u8 ca, cb;

            if ((p->m_18 & 0x20004) == 0x20004) {
                p->m_08[k] &= 0xFF000000;
                p->m_08[k] |= ((u32 *)a)[k + 2] & 0xFFFFFF;
            }
            ca = a->m_u[k];
            cb = a->m_v[k];
            switch (k) {
            case 0:
                p->m_0C = ca;
                p->m_0D = cb;
                break;
            case 1:
                p->m_10 = ca;
                p->m_11 = cb;
                break;
            case 2:
                p->m_14 = ca;
                p->m_15 = cb;
                break;
            case 3:
                p->m_16 = ca;
                p->m_17 = cb;
                break;
            }
        } while (--k >= 0);
        a--;
        idx--;
    } while (--i >= 0);
    return 1;
}

/* The model's primitives given the colours between the key's polygons and its own, by its
 * progress. */
// Each colour is b + (a - b) * t / 0x10000 written out, b's read first: an inline taking a and b
// evaluates a's address first, and the loop's pointers into b then come after a's. The corners'
// colours go through their words' addresses (((u8 *)&a->m_rgb[k])[j]), which keeps a + k * 4 + 8
// for the first byte and a + k * 4 for the others, as the original. b is declared and stepped
// before a, which gives its pointers the original's registers.
int CanimSideBlendPrims(CanimSide *o, CanimSideKey *s, int *m) {
    int i = o->m_count - 1;
    CanimPoly *b = &o->m_polys[i];
    CanimPoly *a = &s->m_polys[i];
    int *idx = &o->m_prims[i];
    Prim50 *prims = PRIMS50(m);

    do {
        Prim50 *p = &prims[*idx];
        u32 f;
        int k;
        int c = a->m_tpage; // stored as read (the original's sh of the loaded byte)

        if (c == 0x40) {
            p->m_12 = c;
            func_80015E04(p);
        }
        f = p->m_18;
        if ((f & 0x20004) == 0x20000) {
            p->m_08c[0] =
                b->m_rgbc[0][0] + (a->m_rgbc[0][0] - b->m_rgbc[0][0]) * o->m_progress / 0x10000;
            p->m_08c[1] =
                b->m_rgbc[0][1] + (a->m_rgbc[0][1] - b->m_rgbc[0][1]) * o->m_progress / 0x10000;
            p->m_08c[2] =
                b->m_rgbc[0][2] + (a->m_rgbc[0][2] - b->m_rgbc[0][2]) * o->m_progress / 0x10000;
        }
        k = (f & 0x18000000) >> 27;
        do {
            u8 ca, cb;

            if ((p->m_18 & 0x20004) == 0x20004) {
                ((u8 *)&p->m_08[k])[0] =
                    ((u8 *)&b->m_rgb[k])[0] +
                    (((u8 *)&a->m_rgb[k])[0] - ((u8 *)&b->m_rgb[k])[0]) * o->m_progress / 0x10000;
                ((u8 *)&p->m_08[k])[1] =
                    ((u8 *)&b->m_rgb[k])[1] +
                    (((u8 *)&a->m_rgb[k])[1] - ((u8 *)&b->m_rgb[k])[1]) * o->m_progress / 0x10000;
                ((u8 *)&p->m_08[k])[2] =
                    ((u8 *)&b->m_rgb[k])[2] +
                    (((u8 *)&a->m_rgb[k])[2] - ((u8 *)&b->m_rgb[k])[2]) * o->m_progress / 0x10000;
            }
            ca = b->m_u[k] + (a->m_u[k] - b->m_u[k]) * o->m_progress / 0x10000;
            cb = b->m_v[k] + (a->m_v[k] - b->m_v[k]) * o->m_progress / 0x10000;
            switch (k) {
            case 0:
                p->m_0C = ca;
                p->m_0D = cb;
                break;
            case 1:
                p->m_10 = ca;
                p->m_11 = cb;
                break;
            case 2:
                p->m_14 = ca;
                p->m_15 = cb;
                break;
            case 3:
                p->m_16 = ca;
                p->m_17 = cb;
                break;
            }
        } while (--k >= 0);
        b--;
        a--;
        idx--;
    } while (--i >= 0);
    return 1;
}

/* Was chunk_51's head: CanimSide's update, CanimVertex (docs/matching/issue-52-langimg-chunk51.md) */

void VecMulToV(Vector3 *d, Vector3 *s, int k) __asm__("VecMulTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void SVecSubToV(SVECTOR *d, SVECTOR *a, SVECTOR *b) __asm__("SVecSubTo");

extern "C" {
// This file's copy of anim.h's PosFromVec, an SVECTOR set from a Vector3, written at its end
// (docs/decomp.md, "Renaming")
void PosFromVec_51(SVECTOR *d, Vector3 *s);

void *__builtin_new(unsigned int n);
void __builtin_vec_delete(void *p);
// A model point (8 bytes): CanimVertex moves them
struct Pt51 {
    short m_00[4];
};
struct Shape51 {
    u8 m_00[0x18];
    Pt51 *m_18;
};
struct Mdl51 {
    u8 m_00[4];
    Shape51 *m_04;
};
// A model's points
#define POINTS51(m) (((Mdl51 *)(m))->m_04->m_18)
// SVecAddTo returns its destination, but CanimVertexApplyKey and CanimVertexUpdate were built against a
// void declaration (with the pointer return, CanimVertexUpdate's first copy loads x and y into $v0 and
// $v1 the other way round)
void SVecAddToV(SVECTOR *d, SVECTOR *a, SVECTOR *b) __asm__("SVecAddTo");
}

int CanimSideUpdate(CanimSide *o) {
    int r = 0;

    if (CanimBaseUpdate(o)) {
        CanimSideKey *a = (CanimSideKey *)o->m_nextKey;
        CanimSideKey *b = (CanimSideKey *)o->m_endKey;

        if (a || b) {
            int *t = gModels->m_items[o->m_model];

            if (!a) {
                a = b;
            }
            if (o->m_duration <= 0) {
                r = CanimSideSetPrims(o, a, t);
            } else {
                r = CanimSideBlendPrims(o, a, t);
            }
        }
    }
    return r;
}

CanimSideKey *CanimSideNewKey(void) {
    return CanimSideKeyInit((CanimSideKey *)__builtin_new(0x18));
}

CanimVertexKey *CanimVertexKeyInit(CanimVertexKey *k) {
    CanimKeyInit(k);
    k->m_points = 0;
    return k;
}

CanimVertex *CanimVertexInit(CanimVertex *o) {
    CanimBaseInit(o);
    CANIM_VTABLE(o) = &gCanimVertexVtable;
    CanimVertexClear(o);
    return o;
}

void CanimVertexClear(CanimVertex *o) {
    o->m_id = 2;
    o->m_model = -1;
    o->m_keys = 0;
    o->m_points = 0;
    o->m_count = 0;
    o->m_offset = 0;
}

void CanimVertexDelete(CanimVertex *o, int flags) {
    CANIM_VTABLE(o) = &gCanimVertexVtable;
    if (o->m_points) {
        __builtin_vec_delete(o->m_points);
        o->m_points = 0;
    }
    CanimBaseDelete(o, flags);
}

/* The step started: with a key, snapped to it, or its points kept (as CanimVertexKeepState);
 * then the base's start. */
void CanimVertexStart(CanimVertex *o, int a, int b, int c, int d) {
    if (o->m_key) {
        if (c) {
            o->ApplyKey();
        } else {
            SVECTOR r;
            SVECTOR *pr = &r;
            int i = o->m_count - 1;
            int *idx = &o->m_points[i];
            SVECTOR *out = &o->m_start[i];
            Pt51 *pts = POINTS51(gModels->m_items[o->m_model]);

            do {
                int k = *idx--;

                out--;
                SVecSubToV(&r, (SVECTOR *)&pts[k], &o->m_offset[k]);
                {
                    short x = r.vx;
                    short y = pr->vy;
                    short z = pr->vz;

                    out[1].vx = x;
                    out[1].vy = y;
                    out[1].vz = z;
                }
            } while (--i >= 0);
        }
    }
    CanimBaseStart(o, a, b, c, d);
}

/* At its key at once: each point, from the last, the key's point moved by its offset
 * (SVecAddTo) into the model's points, and the key's point kept as the step's start. */
void CanimVertexApplyKey(CanimVertex *o) {
    if (o->m_key) {
        SVECTOR a;
        SVECTOR *pa = &a;
        int i = o->m_count - 1;
        SVECTOR *from = &((CanimVertexKey *)o->m_key)->m_points[i];
        SVECTOR *out = &o->m_start[i];
        int *idx = &o->m_points[i];
        SVECTOR *pts = (SVECTOR *)POINTS51(gModels->m_items[o->m_model]);

        do {
            int k = *idx--;

            SVecAddToV(&a, &o->m_offset[k], from--);
            out--;
            {
                short x = a.vx;
                short y = pa->vy;
                short z = pa->vz;

                pts[k].vx = x;
                pts[k].vy = y;
                pts[k].vz = z;
            }
            {
                short x = from[1].vx;
                short y = from[1].vy;
                short z = from[1].vz;

                out[1].vx = x;
                out[1].vy = y;
                out[1].vz = z;
            }
        } while (--i >= 0);
    }
}

/* Its points kept as the step's start: each, from the last, its model point (by its index) less
 * its offset (SVecSubTo). */
void CanimVertexKeepState(CanimVertex *o) {
    SVECTOR r;
    SVECTOR *pr = &r;
    int i = o->m_count - 1;
    int *idx = &o->m_points[i];
    SVECTOR *out = &o->m_start[i];
    Pt51 *pts = POINTS51(gModels->m_items[o->m_model]);

    do {
        int k = *idx--;

        out--;
        SVecSubToV(&r, (SVECTOR *)&pts[k], &o->m_offset[k]);
        {
            short x = r.vx;
            short y = pr->vy;
            short z = pr->vz;

            out[1].vx = x;
            out[1].vy = y;
            out[1].vz = z;
        }
    } while (--i >= 0);
}

/* The model's points set from the key's (with a duration, m_progress of the way from the
 * step's start); 1 if they were set. */
int CanimVertexUpdate(CanimVertex *o) {
    int r = 0;

    if (CanimBaseUpdate(o)) {
        CanimVertexKey *sa = (CanimVertexKey *)o->m_nextKey;
        CanimVertexKey *sb = (CanimVertexKey *)o->m_endKey;

        if (sa || sb) {
            CanimVertexKey *src = sa ? sa : sb;

            if (o->m_duration <= 0) {
                SVECTOR a;
                SVECTOR *pa = &a;
                int i = o->m_count - 1;
                SVECTOR *from = &src->m_points[i];
                SVECTOR *pts = (SVECTOR *)POINTS51(gModels->m_items[o->m_model]);
                int *idx = &o->m_points[i];

                do {
                    int k = *idx--;

                    SVecAddToV(&a, &o->m_offset[k], from--);
                    {
                        short x = a.vx;
                        short y = pa->vy;
                        short z = pa->vz;

                        pts[k].vx = x;
                        pts[k].vy = y;
                        pts[k].vz = z;
                    }
                } while (--i >= 0);
                r = 1;
            } else {
                SVECTOR a;
                Vector3 w, v;
                SVECTOR *pa = &a;
                Vector3 *pw = &w;
                int i = o->m_count - 1;
                SVECTOR *from = &src->m_points[i];
                SVECTOR *off = &o->m_start[i];
                SVECTOR *pts = (SVECTOR *)POINTS51(gModels->m_items[o->m_model]);
                int *idx = &o->m_points[i];

                do {
                    int k = *idx--;
                    SVECTOR *d;

                    SVecSubToV(&a, (SVECTOR *)from, (SVECTOR *)off);
                    {
                        int y = pa->vy;
                        int x = a.vx;
                        int z;

                        v.vx = x;
                        z = pa->vz;
                        v.vy = y;
                        w.vx = x;
                        w.vy = y;
                        v.vz = z;
                        w.vz = z;
                    }
                    VecMulToV(&v, pw, o->m_progress);
                    from--;
                    {
                        int x = v.vx;
                        int y = v.vy;
                        int z = v.vz;

                        w.vx = x;
                        w.vy = y;
                        w.vz = z;
                    }
                    VecShr(pw, 16);
                    d = &pts[k];
                    SVecAddToV(pa, &o->m_offset[k], off);
                    off--;
                    {
                        short x = a.vx;
                        short y = pa->vy;
                        short z = pa->vz;

                        d->vx = x;
                        d->vy = y;
                        d->vz = z;
                    }
                    PosFromVec_51(pa, (Vector3 *)pw);
                    SVecAdd(d, pa);
                } while (--i >= 0);
                r = 1;
            }
        }
    }
    return r;
}

CanimVertexKey *CanimVertexNewKey(void) {
    return CanimVertexKeyInit((CanimVertexKey *)__builtin_new(0x18));
}

void PosFromVec_51(SVECTOR *d, Vector3 *s) {
    short x = s->vx;
    short y = s->vy;
    short z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The file's data (0x800C873C): the animation table and the object animated, then the vtables
 * of its classes, CanimBase, CanimMoveCamera, CanimMove, CanimSide and CanimVertex. */
CanimTable *gCobjetAnims = 0;
Cobjet *gCobjetAnimated = 0;
VtEntry gCanimBaseVtable_def[7] __asm__("gCanimBaseVtable") = {
    VT_NONE,
    VT_FUNC(CanimBaseDelete),
    VT_FUNC(CanimBaseNewKey),
    VT_FUNC(CanimBaseUpdate),
    VT_FUNC(CanimBaseApplyKey),
    VT_FUNC(CanimBaseKeepState),
    VT_FUNC(CanimBaseStart),
};
VtEntry gCanimMoveCameraVtable_def[7] __asm__("_vt.15CanimMoveCamera") = {
    VT_NONE,
    VT_FUNC(CanimMoveCameraDelete),
    VT_FUNC(CanimMoveNewKey),
    VT_FUNC(CanimMoveCameraUpdate),
    VT_FUNC(CanimMoveApplyKey),
    VT_FUNC(CanimMoveKeepState),
    VT_FUNC(CanimMoveStart),
};
VtEntry gCanimMoveVtable_def[7] __asm__("_vt.9CanimMove") = {
    VT_NONE,
    VT_FUNC(CanimMoveDelete),
    VT_FUNC(CanimMoveNewKey),
    VT_FUNC(CanimMoveUpdate),
    VT_FUNC(CanimMoveApplyKey),
    VT_FUNC(CanimMoveKeepState),
    VT_FUNC(CanimMoveStart),
};
VtEntry gCanimSideVtable_def[7] __asm__("_vt.9CanimSide") = {
    VT_NONE,
    VT_FUNC(CanimSideDelete),
    VT_FUNC(CanimSideNewKey),
    VT_FUNC(CanimSideUpdate),
    VT_FUNC(CanimSideApplyKey),
    VT_FUNC(CanimSideKeepState),
    VT_FUNC(CanimSideStart),
};
VtEntry gCanimVertexVtable_def[7] __asm__("_vt.11CanimVertex") = {
    VT_NONE,
    VT_FUNC(CanimVertexDelete),
    VT_FUNC(CanimVertexNewKey),
    VT_FUNC(CanimVertexUpdate),
    VT_FUNC(CanimVertexApplyKey),
    VT_FUNC(CanimVertexKeepState),
    VT_FUNC(CanimVertexStart),
};

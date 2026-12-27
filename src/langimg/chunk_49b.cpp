#include "common.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/canim.h"

/* The scene's animations (canim.h): CanimBase and its keys, CanimMove's start and update;
 * chunk_49 cut at CanimKeyInit, built
 * with -fno-rerun-cse-after-loop (docs/matching/issue-50-langimg-chunk49.md) */

extern "C" {
int abs(int x);
}

// CobjetLink's list (cobjet.h's, which this chunk doesn't include)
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
extern Drv49 *gCobjetAnimated;
void CobjetAnglesCache(Drv49 *o, SVECTOR *a);
void CobjetSetRotationXZY(Drv49 *o, SVECTOR *a, Vector3 *p);
void CobjetSetRotationXYZ(Drv49 *o, SVECTOR *a, Vector3 *p);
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
        if (r && gCobjetAnimated) {
            int mat = o->m_moveBits.m_matSet;

            if (mat) {
                gCobjetAnimated->m_04 |= 0x200;
                SetTransO49(&m, o, q);
                *gCobjetAnimated->m_34 = m;
            } else if (gCobjetAnimated->m_34) {
                VecCopyO49(&pos, o, q);
                ang = o->m_ang;
                CobjetAnglesCache(gCobjetAnimated, &ang);
                if (gCobjetAnimated->m_04 & 0x8000) {
                    CobjetSetRotationXZY(gCobjetAnimated, &ang, &pos);
                } else {
                    CobjetSetRotationXYZ(gCobjetAnimated, &ang, &pos);
                }
                // The moved flag in a local: the original extracts it (sll, sra) where the test
                // alone folds into an andi
                int ps = o->m_moveBits.m_moved;

                // The angles' 24 bits tested shifted to the top (sll 8, as the original): the
                // bit-field's test (signed or not, or read into a local) is an and with 0xFFFFFF
                if (ps || o->m_turnFlags << 8) {
                    gCobjetAnimated->m_04 |= 0x200;
                }
            }
        }
    }
out:
    return r;
}

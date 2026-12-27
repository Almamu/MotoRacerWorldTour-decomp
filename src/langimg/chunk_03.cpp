#include "common.h"
#include "langimg/font.h"
#include "langimg/vrm.h"
#include "langimg/cobjet.h"
#include "gte.h"
#include "match.h"
#include "langimg/ui.h"
#include "langimg/seq.h"
#include "langimg/screen.h"
#include "langimg/display.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-4-langimg-chunk03.md). */

/* The subclasses' constructors set the vtable pointer (Cobjet + 0x50)
 * themselves (cobjet.h). */
#define SET_VTABLE(o, vt) (*(void **)((char *)(o) + 0x50) = (vt))

extern "C" {
extern int D_800CA778;
void func_80018814(void);

// Selects the display's screen i (its vtable's entry 14, DisplaySelectScreen)
#define DISPLAY_SELECT(d, i) \
    do { \
        DisplayVtEntry *_vt = (d)->m_vt; \
        _vt[14].m_func((char *)(d) + _vt[14].m_delta, i); \
    } while (0)
extern u8 D_800C885C;
extern u8 D_800C885D;
extern int D_800C8860;
int func_80077BE4(void *tex, int align, int x, int y);

extern void *D_800C8C0C; // the texts
/* A blink timer: the first of this file's data (0x800C4988). The vtables of
 * the classes before func_80018814 come before it and end their file, so
 * the text code from MatRotationSV on is another file's, and this its. */
int D_800C4988 = 1;
void *func_80086A38(void *texts, int id);
}

static inline Cobjet *Next(Cobjet *o) {
    return o->m_tree ? o->m_tree->m_next : 0;
}

static inline Cobjet *First(Cobjet *o) {
    return o->m_tree ? o->m_tree->m_first : 0;
}

/* Draws the list's objects from start on, n of them: their drawn flags
 * cleared first, then each top object's tree. */
void CobjetListDraw(CobjetList *l, int start, int n) {
    Cobjet **p;
    Cobjet *o;
    int i;

    D_800C8904 = 0;
    if (n > 0) {
        i = n;
        p = l->m_items + start;
        do {
            o = *p;
            if (o && !(o->m_flags & 1)) {
                o->m_drawn = 0;
            }
            p++;
        } while (--i);
        i = n;
        p = l->m_items + start;
        do {
            o = *p;
            if (o && o->m_top && !(o->m_flags & 1)) {
                if (CobjetDrawTree((CobjetModel *)o, 0, 0)) {
                    l->m_drawn++;
                }
            }
            p++;
        } while (--i);
    }
}

/* Makes room for n part numbers. */
int CobjetAllocLods(Cobjet *o, int n) {
    int r = 0;

    if (n > 0) {
        if (o->m_lods) {
            delete[] o->m_lods;
            o->m_lods = 0;
        }
        r = (o->m_lods = new short[n]) != 0;
        o->m_lodCount = n;
        o->m_lod = 0;
    }
    return r;
}

/* The model of the object's current part, or 0. */
int *CobjetGetModel(Cobjet *o) {
    int *r = 0;

    if (o->m_lodCount > 0) {
        r = gModels->m_items[o->m_lods[o->m_lod]];
    }
    return r;
}

/* Sets m_3F, through SceneSoundStop and SceneSoundStart; -1 clears it. */
void CobjetSetSound(Cobjet *o, int v) {
    if (v == -1) {
        if (o->m_sound != v) {
            SceneSoundStop(o);
        }
    } else if (o->m_sound != v) {
        if (o->m_sound != -1) {
            SceneSoundStop(o);
        }
        o->m_sound = v;
        SceneSoundStart(o);
    }
}

void CobjetStartSound(Cobjet *o) {
    CobjetSetSound(o, o->m_startSound);
}

/* Clears m_2C on the object's linked entries with that id (-1: all). */
void CobjetStopAnims(Cobjet *o, int id) {
    CobjetLink *l;

    for (l = o->m_links; l; l = l->m_next) {
        CanimBase *e = gCobjetAnims->m_items[l->m_index];

        if (e && (id == -1 || e->m_id == id)) {
            e->m_nextKey = 0;
        }
    }
}

/* Restarts the object's linked entries with that id (-1: all). */
void CobjetRestartAnims(Cobjet *o, int id) {
    CobjetLink *l;

    for (l = o->m_links; l; l = l->m_next) {
        CanimBase *e = gCobjetAnims->m_items[l->m_index];

        if (e && (id == -1 || e->m_id == id)) {
            CanimSeek(e, 0, 0, 0);
            e->ApplyKey();
            e->Start(0, 0, 1, -1);
        }
    }
}

/* Applies a linked entry to the object once (flags 0xF000 force it, 0xF00
 * holds it back): for types 3 to 5, on an object without a matrix, its
 * position and func_80016998. */
int CobjetApplyAnim(Cobjet *o, CanimMove *e) {
    int r = 0;
    int ok;
    int unused[8]; /* the frame's 0x20 bytes of locals */

    if (!(e->m_flags & 0xF00)) {
        gCobjetAnimated = o;
        if (e->m_flags & 0xF000) {
            o->m_flags |= 0x200;
            ok = 1;
        } else {
            ok = e->Update();
        }
        if (ok) {
            switch (e->m_id) {
            case 3:
            case 4:
            case 5:
                if (!o->m_matp) {
                    Vector3 *p = &e->m_pos;

                    if ((e->m_moveFlags << 16) >> 28) { /* bits 12-15, signed */
                        o->m_flags |= 0x200;
                        o->m_matp->t[0] = p->vx;
                        o->m_matp->t[1] = p->vy;
                        o->m_matp->t[2] = p->vz;
                    }
                    if (e->m_turnFlags << 8) { /* bits 0-23 */
                        func_80016998(o, &e->m_ang);
                        o->m_flags |= 0x200;
                    }
                }
                break;
            default:
                o->m_flags |= 0x200;
                break;
            }
            e->m_flags &= ~0xF000;
            r = 1;
        }
    }
    return r;
}

/* Puts an object in the list's slot i, the one there removed first. */
int CobjetListSet(CobjetList *l, int i, Cobjet *o) {
    int r = 0;

    if (l->m_items && i >= 0 && i < l->m_count) {
        CobjetListDelete(l, i);
        r = 1;
        l->m_items[i] = o;
    }
    return r;
}

/* Deletes the object in the list's slot i. */
void CobjetListDelete(CobjetList *l, int i) {
    if (l->m_items && i >= 0 && i < l->m_count && l->m_items[i]) {
        delete l->m_items[i];
        l->m_items[i] = 0;
    }
}

/* The list's object of that name, or 0. */
Cobjet *CobjetListFind(CobjetList *l, const char *name, int len) {
    Cobjet *r = 0;
    int i = CobjetListFindIndex(l, name, len);

    if (i != -1) {
        r = l->m_items[i];
    }
    return r;
}

/* The slot of the list's last object of that name (lower-cased, at most
 * len characters; -1: whole), or -1. */
int CobjetListFindIndex(CobjetList *l, const char *name, int len) {
    char buf[32];
    int r = -1;
    int count = l->m_count;
    int n;
    int i;
    char *p;
    u8 c;
    Cobjet **o;
    const char *q;

    if (name && count > 0) {
        p = buf;
        q = name;
        n = 31;
        if (len > 0 && n < len) {
            n = len;
        }
        c = *name;
        *p = c;
        goto lower;
    next:
        q++;
        c = *q;
        if (!*(s8 *)q) {
            goto end;
        }
        *p = c;
    lower:
        if (c >= 'A' && c <= 'Z') {
            *p = c + 0x20;
        }
        p++;
        if (--n > 0) {
            goto next;
        }
    end:
        i = count - 1;
        *p = 0;
        o = &l->m_items[i];
        if (o) {
            if (len != -1) {
                do {
                    if (*o && (*o)->Equals(buf, len, 1)) {
                        r = i;
                        break;
                    }
                    i--;
                    o--;
                } while (i >= 0);
            } else {
                do {
                    if (*o && (*o)->Equals(buf, 0x20, 1)) {
                        r = i;
                        break;
                    }
                    i--;
                    o--;
                } while (i >= 0);
            }
        }
    }
    return r;
}

/* The list's first free slot, or -1. */
int CobjetListFreeSlot(CobjetList *l) {
    int r = -1;
    int i;
    Cobjet **p;

    if (l->m_items) {
        int n;
        int none;

        /* an empty loop keeps i = 0 before the loads (found by the permuter) */
        do {
            i = 0;
        } while (0);
        n = l->m_count;
        p = l->m_items;
        none = -1;
    top:
        if (i < n) {
            if (!*p) {
                r = i;
            }
            p++;
            i++;
            if (r == none) {
                goto top;
            }
        }
    }
    return r;
}

/* The list's object whose tree has child first or next (CobjetListFindParentIndex). */
Cobjet *CobjetListFindParent(CobjetList *l, Cobjet *child, int *first) {
    int i = CobjetListFindParentIndex(l, child, first);
    Cobjet *r = 0;

    if (i >= 0) {
        r = l->m_items[i];
    }
    return r;
}

/* The slot of the list's object whose tree has child as its first child
 * (*first = 1) or next sibling (*first = 0), or -1. */
int CobjetListFindParentIndex(CobjetList *l, Cobjet *child, int *first) {
    int r = -1;
    int i;

    *first = 1;
    if (child && l->m_items) {
        int one;
        int none;

        i = 0;
        one = 1;
        none = -1;
    top:
        if (i < l->m_count) {
            Cobjet *o = l->m_items[i];

            if (o && o->m_tree) {
                if (o->m_tree->m_first == child) {
                    r = i;
                    *first = one;
                } else if (o->m_tree->m_next == child) {
                    r = i;
                    *first = 0;
                }
            }
            i++;
            if (r == none) {
                goto top;
            }
        }
    }
    return r;
}

/* CobjetCameraMotion's constructor: no target. */
CobjetCameraMotion *CobjetCameraMotionInit(CobjetCameraMotion *o) {
    CobjetInit(o);
    SET_VTABLE(o, gCobjetCameraMotionVtable);
    o->m_target = -1;
    return o;
}

/* CobjetLightMotion's constructor. */
CobjetLightMotion *CobjetLightMotionInit(CobjetLightMotion *o) {
    CobjetInit(o);
    SET_VTABLE(o, gCobjetLightMotionVtable);
    o->m_54 = -1;
    return o;
}

/* CobjetInterface's constructor: a tree of its own. */
CobjetInterface *CobjetInterfaceInit(CobjetInterface *o) {
    CobjetTree *t;

    CobjetInit(o);
    SET_VTABLE(o, gCobjetInterfaceVtable);
    o->m_ownTree.m_first = 0;
    o->m_ownTree.m_next = 0;
    t = (CobjetTree *)__builtin_new(sizeof(CobjetTree));
    t->m_first = 0;
    t->m_next = 0;
    o->m_tree = t;
    o->m_58 = 0;
    o->m_54 = 0;
    o->m_5C = 0;
    return o;
}

/* CobjetInterface's destructor. */
void CobjetInterfaceDelete(CobjetInterface *o, int flags) {
    SET_VTABLE(o, gCobjetInterfaceVtable);
    if (o->m_tree) {
        __builtin_delete(o->m_tree);
        o->m_tree = 0;
    }
    CobjetDelete(o, flags);
}

/* Puts g in the list's tree in front of c: g takes c's place and c
 * becomes g's first child. */
void CobjetInterfaceInsert(CobjetList *l, CobjetInterface *g, Cobjet *c) {
    int first;
    Cobjet *parent;
    Cobjet *last;
    Cobjet *prev;
    int n;

    if (g && c) {
        parent = CobjetListFindParent(l, c, &first);
        last = c;
        prev = parent;
        if (first) {
            prev = 0;
        }
        while (Next(last)) {
            prev = last;
            last = Next(last);
        }
        if (!last->m_tree) {
            last->m_tree = &g->m_ownTree;
        }
        if (first) {
            n = CobjetCountNext(c);
            if (n >= 2) {
                if (parent) {
                    parent->m_tree->m_first = last;
                }
                last->m_tree->m_next = Next(c);
                prev->m_tree->m_next = g;
                c->m_tree->m_next = First(g);
                g->m_tree->m_first = c;
                g->m_54 = prev;
                g->m_5C = 0;
            } else if (n == 1) {
                if (parent) {
                    parent->m_tree->m_first = last;
                }
                last->m_tree->m_next = g;
                c->m_tree->m_next = First(g);
                g->m_tree->m_first = c;
                g->m_54 = last;
                g->m_5C = 0;
            } else {
                if (parent) {
                    parent->m_tree->m_first = g;
                }
                c->m_tree->m_next = g->m_58;
                g->m_tree->m_first = c;
                g->m_54 = parent;
                g->m_5C = 1;
            }
        } else {
            g->m_5C = 0;
            if (parent) {
                parent->m_tree->m_next = last;
            }
            if (c == prev) {
                last->m_tree->m_next = g;
                g->m_54 = last;
            } else {
                last->m_tree->m_next = Next(c);
                prev->m_tree->m_next = g;
                g->m_54 = prev;
            }
            g->m_tree->m_first = c;
            c->m_tree->m_next = g->m_58;
        }
    }
    CobjetListFindTops(l);
}

/* Next, computed into a local first */
static inline Cobjet *NextOf(Cobjet *o) {
    Cobjet *n = 0;

    if (o->m_tree) {
        n = o->m_tree->m_next;
    }
    return n;
}

/* Takes g out of the list's tree again (CobjetInterfaceInsert's undo). */
void CobjetInterfaceRemove(CobjetList *l, CobjetInterface *g) {
    Cobjet *o;
    Cobjet *next;
    int found;

    if (g) {
        if (g->m_54) {
            if (g->m_5C) {
                Cobjet *c = g->m_tree->m_first;

                c->m_tree->m_next = 0;
                g->m_54->m_tree->m_first = c;
            } else {
                g->m_54->m_tree->m_next = g->m_tree->m_first;
            }
        }
        o = g->m_tree->m_first;
        if (o) {
            next = NextOf(o);
            found = 0;
            if (g->m_58 && next) {
            loop:
                if (!o) {
                    goto out;
                }
                if (next == g->m_58) {
                    found = 1;
                    o->m_tree->m_next = 0;
                } else {
                    o = next;
                    if (next) {
                        next = NextOf(next);
                    }
                }
                if (found) {
                    goto out;
                }
                if (next) {
                    goto loop;
                }
            }
        }
    out:
        g->m_tree->m_first = g->m_58;
        g->m_54 = 0;
    }
    CobjetListFindTops(l);
}

/* Sets and clears flags on the list's objects from..to. */
void CobjetListSetFlags(CobjetList *l, int set, int clear, int from, int to) {
    Cobjet **p = l->m_items + from;
    int n;

    if (to >= l->m_count) {
        to = l->m_count - 1;
    }
    n = to - from + 1;
    if (n > 0) {
        do {
            if (*p) {
                (*p)->m_flags = ((*p)->m_flags | set) & ~clear;
            }
            p++;
        } while (--n);
    }
}

/* Resolves the texture blocks of the list's models and prims once ("BLKS"
 * blocks become addresses), and the 2D item lists' (UiListResolve). */
void CobjetListResolveTextures(CobjetList *l) {
    int i;

    for (i = 0; i < l->m_count; i++) {
        int done = 0x20000000;
        int magic = 0x534B4C42;
        int two = 2;
        Cobjet *o = l->m_items[i];
        int *prim;

        if (!o) {
            continue;
        }
        /* an empty loop around the rest: its registers' weights (found by the
         * permuter) */
        do {
            if (o->m_flags & 1) {
                if (!(o->m_flags & 0x40)) {
                    continue;
                }
                prim = *(int **)&o->m_pos.vz;
            } else if (o->m_flags & 0x2000) {
                VrmChunk *b = VrmFindChunk(((CobjetModel *)o)->m_54);

                if (b && b->m_tag == magic) {
                    ((CobjetModel *)o)->m_54 = (int)(gVrmData + b->m_offset);
                }
                continue;
            } else if (o->m_flags & 0x40) {
                prim = ((CobjetModel *)o)->m_prim;
            } else {
                continue;
            }
            if (!(prim[0] & 7)) {
                if (gVrmChunks && !(prim[0] & done)) {
                    VrmChunk *b = VrmFindChunk(prim[2]);

                    if (b && b->m_tag == magic) {
                        prim[2] = (int)(gVrmData + b->m_offset);
                    }
                    prim[0] |= done;
                }
            } else if ((prim[0] & 7) == two) {
                UiListResolve((UiList *)prim[2]);
            }
        } while (0);
    }
}

/* Waits a little: longer the first time. */
void func_80018814(void) {
    int i;

    if (++D_800CA778 == 1) {
        i = 10;
        while (i--) {
        }
    }
    i = 32;
    while (i--) {
    }
}

/* CobjetCameraMotion's destructor. */
void CobjetCameraMotionDelete(CobjetCameraMotion *o, int flags) {
    CobjetDelete(o, flags);
}

/* CobjetLightMotion's destructor. */
void CobjetLightMotionDelete(CobjetLightMotion *o, int flags) {
    CobjetDelete(o, flags);
}

/* A rotation matrix from three angles (MatRotation). */
void MatRotationSV(MATRIX *m, SVECTOR *r) {
    MatRotation(m, r->vx, r->vy, r->vz);
}

/* An item's alignment flags (UiListDraw's), from its bits 11-14. */
int CobjetTextAlign(int *item) {
    int r = 0;

    switch ((*(u32 *)item >> 11) & 0xF) {
    case 0:
        r = 0;
        break;
    case 1:
        r = 0x10;
        break;
    case 2:
        r = 0x20;
        break;
    case 3:
        r = 0x100;
        break;
    case 4:
        r = 0x110;
        break;
    case 5:
        r = 0x120;
        break;
    case 6:
        r = 0x200;
        break;
    case 7:
        r = 0x210;
        break;
    case 8:
        r = 0x220;
        break;
    }
    return r;
}

/* The body in the function itself, the pos and difference reads with the first word through the
 * struct and the others through a pointer (as CobjetDrawPrim; pos's pointer a function-level local
 * set after the identity, the permuter's find in group 1af), the calls through inlines so their
 * stack addresses are recomputed, the ZSF as single ctc2s and the vertex's 0s as constants give
 * the original's instructions. The rest is sched1's and sched2's and is held with workarounds
 * (groups D25b, D25c):
 * - &m in $a1, the stores through it: o is read through a copy pinned to $a1 (so pos's copy reads
 *   the hard register, and &m's set into it can't move above the copy), &m in a local pinned to
 *   $a1 behind OPAQUE (so CSE doesn't put it back in a pseudo copied into $a1);
 * - the view's copy into $s0 first: a DELAY_SLOT_BARRIER() before the body keeps the parameters'
 *   copies above it (else the copy sinks below pos's, raised to the call's $a0 move);
 * - sxy's copy into $s1 among the identity's stores, after pos.vx's load: sxy is read after the
 *   barrier through a copy pinned to $a2 behind OPAQUE, then copied into a plain local. The asm
 *   then neither sets $s1 nor needs reload's copy into it, so the copy into $s1 is an ordinary
 *   move that sched2 places in the cycle the load is blocked (an OPAQUE on the local itself took
 *   that cycle, and the move then came above the load). */
static inline void Mul03(MATRIX *a, MATRIX *b, MATRIX *c) {
    MatMul(a, b, c);
}

static inline void Tr03(long *a, long *b) {
    VecRotateGte((Vector3 *)a, (Vector3 *)b);
}

/* Where an object's position is on screen, seen through view. */
void CobjetScreenPosition(MATRIX *view, Cobjet *o, long *sxy) {
    Vector3 pos;
    MATRIX rot;
    MATRIX m;
    long d[3];
    long *a;
    long *b;
    CameraLens *l;
    int zsf3, zsf4;
    int tx, ty, tz;
    int r;
    Vector3 *p;
    long *s;
    register MATRIX *q asm("$5");

    DELAY_SLOT_BARRIER();              // the parameters' copies above the body
    register Cobjet *oo asm("$5") = o; // pos's copy reads $a1 itself
    pos = oo->m_pos;
    register long *t asm("$6") = sxy; // read after the barrier
    OPAQUE(t);                        // the copy into $s1 a move of its own
    s = t;
    q = &m;
    OPAQUE(q); // the stores through $a1, not a pseudo
    m.m[0][0] = q->m[1][1] = q->m[2][2] = 0x1000;
    m.m[0][1] = m.m[0][2] = 0;
    m.m[1][0] = m.m[1][2] = 0;
    m.m[2][0] = m.m[2][1] = 0;
    p = &pos;
    {
        long x = pos.vx;
        long y = p->vy;
        long w = p->vz;

        m.t[0] = x;
        m.t[1] = y;
        m.t[2] = w;
    }
    Mul03(view, q, &rot);
    {
        long x = m.t[0];

        a = m.t;
        x -= view->t[0];
        b = view->t;
        {
            long y = a[1];
            long z = a[2];

            y -= b[1];
            z -= b[2];
            d[0] = x;
            d[1] = y;
            d[2] = z;
        }
    }
    Tr03(d, rot.t);
    l = gCamera->m_lens;
    {
        int num = l->m_1C << 16;
        int h = l->m_14 << 14;

        zsf3 = num / ((l->m_14 << 15) + h);
        zsf4 = num / (l->m_14 << 16);
    }
    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
    tx = rot.t[0] >> 2;
    ty = rot.t[1] >> 2;
    tz = rot.t[2] >> 2;
    GTE_SET_ROT_A23(&rot);
    GTE_CTC2(tx, 5);
    GTE_CTC2(ty, 6);
    GTE_CTC2(tz, 7);
    GTE_MTC2(0, 0);
    GTE_MTC2(0, 1);
    GTE_RTPS();
    GTE_MFC2(r, 14);
    *s = r;
}

/* The box's two links through ADD_PRIM_E, the second packet's pointer in a
 * variable of its own and its tag stored through q, the virtual call
 * returning int (docs/matching/issue-4-langimg-chunk03.md). */
/* Draws a prim's text at (x, y) if on screen, by its kind (plain, shadowed,
 * boxed, blinking) or typed out; page is its colour, halved. */
void CobjetTextDrawLetters(int *prim, int page, int x, int y) {
    int saved = gDisplay->m_screens.m_cur;

    if (gFontTable) {
        u8 *font = (u8 *)KeyTableKey(gFontTable, ((u32)prim[0] >> 8) & 7);

        if (font) {
            u8 *c = (u8 *)&page;

            c[0] >>= 1;
            c[1] >>= 1;
            c[2] >>= 1;
            c[3] >>= 1;
            if ((prim[0] & 0xF8) != 0xF8) {
                DISPLAY_SELECT(gDisplay, (prim[0] << 24) >> 27);
            }
            if (x >= gScreen->x && y >= gScreen->y && x < gScreen->w && y < gScreen->h) {
                void *text = 0;

                if (prim[0] & 0x40000) {
                    if (((short *)prim)[4] != -1) {
                        text = func_80086A38(D_800C8C0C, ((short *)prim)[4]);
                    }
                } else {
                    text = (void *)prim[3];
                }
                if (text && *(s8 *)text) {
                    int align = CobjetTextAlign(prim) | (((u32)prim[0] >> 15) & 7);

                    if (!(prim[0] & 0x400000)) {
                        int col;

                        if (gFontMode != 8 || gFontGrey != 0x80) {
                            gFontMode = 8;
                            gFontGrey = 0x80;
                            FontSetColour();
                        }
                        gFontFlags = align;
                        col = page & 0xFFFFFF;
                        if (col != gFontColour) {
                            gFontColour = col;
                            FontSetColour();
                        }
                        switch (((u32)prim[0] >> 25) & 0xF) {
                        case 0:
                        case 2:
                            FontDrawText((Font *)font, (char *)text, x, y);
                            break;
                        case 1:
                            FontDrawText((Font *)font, (char *)text, x, y);
                            if (gFontColour) {
                                gFontColour = 0;
                                FontSetColour();
                            }
                            FontDrawText((Font *)font, (char *)text, x + font[0] / 9,
                                         y + font[0] / 10);
                            break;
                        case 3: {
                            int r = FontDrawText((Font *)font, (char *)text, x, y);
                            int x0 = x - 2;
                            int y0 = y + 1;
                            int w = r & 0xFFFF;
                            int h = r >> 16;
                            u_long *p;
                            int code;

                            switch (align & 0xF0) {
                            case 0x10:
                                w /= 2;
                            case 0x20:
                                x0 -= w;
                            }
                            switch (align & 0xF00) {
                            case 0x100:
                                h /= 2;
                            case 0x200:
                                y0 -= h;
                            }
                            {
                                int xy0 = XY(x0, y0);
                                int x1 = (x + w + 2) & 0xFFFF;
                                int xy1 = x1 | (y0 << 16);
                                int y1 = y + h - 2;
                                u_long *q;
                                u_long *p2;

                                code = 0x40FFFFFF;
                                p = (u_long *)gPacketNext;
                                p[0] = 0x03000000;
                                p[1] = code;
                                p[2] = xy0;
                                p[3] = xy1;
                                ADD_PRIM_E(gOt + 1, gPacketNext);
                                p2 = (u_long *)gPacketNext;
                                q = p2 + 4;
                                gPacketNext = (u8 *)q;
                                q[0] = 0x06000000;
                                q[6] = 0x55555555;
                                q[1] = 0x4CFFFFFF;
                                q[2] = xy0;
                                q[3] = (x0 & 0xFFFF) | (y1 << 16);
                                q[4] = x1 | (y1 << 16);
                                q[5] = xy1;
                                ADD_PRIM_E(gOt + 1, gPacketNext);
                            }
                            gPacketNext += 0x1C;
                            break;
                        }
                        case 5:
                            if (D_800C4988 > 1000) {
                                FontDrawText((Font *)font, (char *)text, x, y);
                                if (D_800C4988 > 2000) {
                                    D_800C4988 = 0;
                                }
                            }
                            break;
                        case 4:
                            break;
                        }
                    } else {
                        int n;
                        int k;

                        if (prim[0] & 0x800000) {
                            u8 m;

                            gFontFlags = align | 0x8000;
                            m = ((u8 *)prim)[0x13];
                            if (gFontMode != m || gFontGrey != 0x80) {
                                gFontMode = m;
                                gFontGrey = 0x80;
                                FontSetColour();
                            }
                            n = ((u8 *)prim)[0x10];
                        } else {
                            if (gFontMode != 8 || gFontGrey != 0x80) {
                                gFontMode = 8;
                                gFontGrey = 0x80;
                                FontSetColour();
                            }
                            gFontFlags = align;
                            if (page != gFontColour) {
                                gFontColour = page;
                                FontSetColour();
                            }
                            n = -1;
                        }
                        k = ((u8 *)prim)[0x11];
                        FontDrawEditing((Font *)font, (char *)text, x, y, n, (s8 *)prim + 0x12, &k);
                        ((u8 *)prim)[0x11] = k;
                    }
                }
            }
        }
    }
    DISPLAY_SELECT(gDisplay, saved);
}

/* The box's two links through ADD_PRIM_E as CobjetTextDrawLetters's, the flipped
 * corners' x - 1 in a temporary of each case, and D_800C885D stored in both
 * branches (docs/matching/issue-4-langimg-chunk03.md). */
/* Draws a prim's 2D item at (x, y) if on screen: a texture (with a white
 * frame for kind 6), or a list of items; page is its colour, halved. */
void CobjetTextDrawItem(int *prim, int page, int x, int y) {
    int saved;
    int align;
    u8 *c;

    saved = gDisplay->m_screens.m_cur;
    if ((prim[0] & 0xF8) != 0xF8) {
        DISPLAY_SELECT(gDisplay, (prim[0] << 24) >> 27);
    }
    if (x >= gScreen->x && y >= gScreen->y && x < gScreen->w && y < gScreen->h) {
        if (!(prim[0] & 0x380000)) {
            D_800C885C = 8;
            D_800C885D = 0x80;
        } else {
            D_800C885C = (((prim[0] << 10) >> 29) - 1) | 0xC;
            D_800C885D = 0x80;
        }
        c = (u8 *)&page;
        c[0] >>= 1;
        c[1] >>= 1;
        c[2] >>= 1;
        c[3] >>= 1;
        D_800C8860 = page;
        align = CobjetTextAlign(prim);
        if (!(prim[0] & 7)) {
            UiTexture *t = (UiTexture *)prim[2];

            if (t) {
                func_80077BE4(t, align, x, y);
                if ((prim[0] & 0x1E000000) == 0x6000000) {
                    int x0 = x;
                    int y0 = y;
                    int w = t->u1 - t->u0 + 1;
                    int h = t->v2 - t->v0 + 1;
                    u_long *p;
                    int code;
                    int xh, xf, yh, yf;

                    switch (align & 0xF0) {
                    case 0x10:
                        w /= 2;
                        xh = x - 1;
                        x0 = xh - w;
                        break;
                    case 0x20:
                        xf = x - 1;
                        x0 = xf - w;
                        w = 0;
                        break;
                    case 0:
                        x0 = x - 1;
                        break;
                    }
                    switch (align & 0xF00) {
                    case 0x100:
                        h /= 2;
                        yh = y - 1;
                        y0 = yh - h;
                        break;
                    case 0x200:
                        yf = y - 1;
                        y0 = yf - h;
                        h = 0;
                        break;
                    case 0:
                        y0 = y - 1;
                        break;
                    }
                    {
                        int xy0 = XY(x0, y0);
                        int x1 = (x + w) & 0xFFFF;
                        int xy1 = x1 | (y0 << 16);
                        int y1 = y + h;
                        u_long *q;
                        u_long *p2;

                        code = 0x40FFFFFF;
                        p = (u_long *)gPacketNext;
                        p[0] = 0x03000000;
                        p[1] = code;
                        p[2] = xy0;
                        p[3] = xy1;
                        ADD_PRIM_E(gOt + 1, gPacketNext);
                        p2 = (u_long *)gPacketNext;
                        q = p2 + 4;
                        gPacketNext = (u8 *)q;
                        q[0] = 0x06000000;
                        q[6] = 0x55555555;
                        q[1] = 0x4CFFFFFF;
                        q[2] = xy0;
                        q[3] = (x0 & 0xFFFF) | (y1 << 16);
                        q[4] = x1 | (y1 << 16);
                        q[5] = xy1;
                        ADD_PRIM_E(gOt + 1, gPacketNext);
                    }
                    gPacketNext += 0x1C;
                }
            }
        } else {
            UiListDraw((UiList *)prim[2], x, y, align);
        }
    }
    DISPLAY_SELECT(gDisplay, saved);
}

/* Draws a flat text at its position (its flags' bits 11-21 x, 22-31 y), in
 * its colour or its text's. */
void Cobjet2dVFontsDraw(Cobjet2dVFonts *o) {
    int *prim = (int *)o->m_text;
    u32 f;
    int page;

    if (prim && ((f = o->m_flags) & 2)) {
        /* the page tested twice and the prim read again: the original's
         * shape (found by the permuter) */
        page = prim[1];
        if (o->m_colour) {
            page = o->m_colour ? o->m_colour : prim[1];
        }
        if ((((int *)o->m_text)[0] & 7) == 1) {
            CobjetTextDrawLetters((int *)o->m_text, page, (f >> 11) & 0x7FF, f >> 22);
        } else {
            CobjetTextDrawItem((int *)o->m_text, page, (f >> 11) & 0x7FF, f >> 22);
        }
    }
}

/* Starts a sequence: its objects' flags and m_3F set, and their linked
 * entries restarted, forwards or (back) backwards. Returns whether it has
 * entries. */
int SeqStart(Seq *s, int a, int back, int c) {
    SeqEntry *e;

    s->m_state = 1;
    for (e = s->m_entries; e; e = e->m_next) {
        int seen = 0x10000002;
        int both = 0x180000;
        int keep = ~0x100000;
        int none = 0xFFF000;
        CobjetList *objs;
        Cobjet *o = 0;
        CanimMove *k;
        CobjetLink *l;
        int dir;

        objs = s->m_objs;
        if (e->m_obj >= 0) {
            o = objs->m_items[e->m_obj];
        }
        if (!o || (o->m_flags & 1)) {
            continue;
        }
        if (s->m_mode >= 5 && s->m_mode <= 7) {
            o->m_flags |= seen;
        }
        if ((o->m_flags & both) == both) {
            o->m_flags &= keep;
        }
        CobjetSetSound(o, e->m_3F);
        if ((*(int *)e & none) == none) {
            continue;
        }
        k = (CanimMove *)s->m_links->m_items[e->m_link];
        k->m_flags &= ~0xF00;
        l = o->m_links;
        if (l) {
            CanimBase *x = s->m_links->m_items[l->m_index];

            if (x && x != k && x->m_id == k->m_id) {
                x->m_nextKey = 0;
            }
        }
        // The original only walks the rest of the list: its first entry is
        // the only one tested (the loop's branch goes back to the m_next load)
        do {
            l = l->m_next;
        } while (l);
        if (!a && (u32)(k->m_id - 3) < 3) {
            CobjetGetPosition(o, &k->m_pos);
            CobjetGetAngles(o, &k->m_ang);
        }
        dir = back ? -1 : 1;
        if (k->m_play == 2 && k->m_nextKey && !a && dir == ((k->m_flags << 28) >> 28)) {
            continue;
        }
        CanimSeek(k, back ? -1 : 1, &c, 0);
        k->Start(1000, dir, a, c);
    }
    return s->m_entries != 0;
}

/* The .sbss of the matrix stack's file (chunk_02a, 02b, 02d and this chunk up
 * to CobjetLightMotionDelete, after func_80018814, its static initializer,
 * whose users count is D_800CA778): 0x800CA350, in this order, under names of
 * their own so the order is theirs (docs/data_map.md, ".bss"). */
extern "C" {
MATRIX gCobjetMatrixStack_def[32] asm("gCobjetMatrixStack");
Cobjet *gCobjetAngleObjects_def[10] asm("gCobjetAngleObjects");
int D_800CA778_def asm("D_800CA778");
SVECTOR gCobjetAngles_def[10] asm("gCobjetAngles");
}

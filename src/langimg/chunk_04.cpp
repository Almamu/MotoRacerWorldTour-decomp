#include "common.h"
#include "langimg/font.h"
#include "langimg/seq.h"
#include "langimg/mr3.h"
#include "langimg/ui.h"
#include "gte.h"
#include "langimg/collision.h"
#include "langimg/dashboard.h"
#include "match.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-5-langimg-chunk04.md). */

extern "C" {

extern u8 D_800C885C;     // the text's mode
extern u8 D_800C885D;     // its brightness
extern int D_800C8860;    // its colour
extern int D_800CBD58;    // the font
extern char D_800C498C[]; // "%d"
extern "C" int sprintf(char *buf, const char *fmt, ...);
extern u8 *D_800CC030[];        // the textures, by id
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)

struct Hist04 {
    CollFace *m_00;
    CollFace *m_04;
};
void *memset(void *p, int c, unsigned n);
}

/* A sequence's frame: each entry's linked object applied
 * (CobjetApplyAnim), the state set while any is running, the object
 * types seen flagged in gRace; and when it has stopped, its objects
 * reset. Returns its state. */
int SeqStep(Seq *s) {
    SeqEntry *e;
    SeqEntry *f;
    int *seen;
    int prev;
    int st;

    s->m_state = 0;
    if ((e = s->m_entries)) {
        seen = 0;
        if (gRace) {
            seen = (int *)gRace->m_E4; // 4 flags, one per object type
        }
        for (; e; e = e->m_next) {
            Cobjet *o = 0;
            int i = e->m_obj;
            CobjetList *objs = s->m_objs;
            CanimMove *k;
            int st;
            int run;

            if (i >= 0) {
                o = objs->m_items[i];
            }
            if (!o || (o->m_flags & 0x100000) || (*(int *)e & 0xFFF000) == 0xFFF000) {
                continue;
            }
            k = (CanimMove *)s->m_links->m_items[e->m_link];
            st = s->m_state;
            run = 0;
            if ((k->m_flags & 0xF00) || CobjetApplyAnim(o, k)) {
                run = 1;
            }
            s->m_state = st | run;
            if (seen) {
                int t = ((u32)(o->m_flags & 0xC0000000) >> 30) - 1;

                if (t >= 0) {
                    int *p = (int *)((char *)seen + (t << 2));

                    if (!*p) {
                        *p = 1;
                    }
                }
            }
        }
    }
    if ((prev = s->m_prev) && !(st = s->m_state)) {
        if ((st = s->m_reset)) {
            SeqFlagObjects(s, 0x180000, 0);
        }
        for (f = s->m_entries; f; f = f->m_next) {
            Cobjet *o = 0;
            int i = f->m_obj;
            CobjetList *objs = s->m_objs;

            if (i >= 0) {
                o = objs->m_items[i];
            }
            if (o && !(o->m_flags & 1)) {
                CobjetStartSound(o);
            }
        }
    }
    return s->m_state;
}

/* Sets and clears flags on the sequence's objects. Returns whether it has
 * entries. */
int SeqFlagObjects(Seq *s, int set, int clear) {
    SeqEntry *e;

    if (s->m_objs && (e = s->m_entries)) {
        do {
            if (e->m_obj != -1) {
                Cobjet *o = 0;
                int i = e->m_obj;
                CobjetList *objs = s->m_objs;

                if (i >= 0) {
                    o = objs->m_items[i];
                }
                if (o) {
                    o->m_flags = (o->m_flags | set) & ~clear;
                }
            }
        } while ((e = e->m_next));
    }
    return s->m_entries != 0;
}

/* Clears m_2C on the sequence's linked entries with that id (-1: all). */
void SeqResetLinks(Seq *s, int id) {
    SeqEntry *e;

    if (s->m_links && (e = s->m_entries)) {
        do {
            if (e->m_link != -1) {
                CanimBase *x = s->m_links->m_items[e->m_link];

                if (x && (id == -1 || x->m_id == id)) {
                    x->m_nextKey = 0;
                }
            }
        } while ((e = e->m_next));
    }
}

/* Sets the direction of the sequence's linked entries with that id. */
void SeqTurnLinks(Seq *s, int dir, int id) {
    SeqEntry *e;

    if (s->m_links && (e = s->m_entries)) {
        do {
            if (e->m_link != -1) {
                CanimBase *x = s->m_links->m_items[e->m_link];

                if (x && (id == -1 || x->m_id == id)) {
                    int v = (dir & 0xF) << 8;

                    x->m_flags = (x->m_flags & ~0xF00) | v;
                }
            }
        } while ((e = e->m_next));
    }
}

/* The set's sequence of that name, or 0. */
Seq *SeqSetFind(SeqSet *set, const char *name) {
    Seq *s = set->m_first;
    Seq *r = 0;

    if (name && *(s8 *)name && s) {
        do {
            if (!stricmp(name, s->Get())) {
                r = s;
            } else {
                s = s->m_next;
            }
        } while (s && !r);
    }
    return r;
}

/* Starts a sequence (SeqStart) if it has entries; returns its count. */
int SeqSetStart(SeqSet *set, Seq *s, int a, int back, int c) {
    int r = 0;

    if (s) {
        r = s->m_count;
        if (r > 0) {
            SeqStart(s, a, back, c);
        }
    }
    return r;
}

/* Starts the set's sequence of that name. */
int SeqSetStartNamed(SeqSet *set, const char *name, int a, int back, int c) {
    return SeqSetStart(set, SeqSetFind(set, name), a, back, c);
}

/* Resets the flags of the set's sequences of a mode (0: all). */
void SeqSetReset(SeqSet *set, int mode) {
    Seq *s;

    for (s = set->m_first; s; s = s->m_next) {
        if (!mode || s->m_mode == mode) {
            SeqFlagObjects(s, 0x180000, 0);
        }
    }
}

/* A frame of the set's sequences: the stopped ones' flags cleared, the
 * running ones stepped (SeqStep). Returns their results, or'ed. */
int SeqSetStep(SeqSet *set) {
    Seq *s;

    for (s = set->m_first; s; s = s->m_next) {
        int st = s->m_state;

        if (st) {
            SeqFlagObjects(s, 0, 0x200);
        }
    }
    set->m_0C = set->m_08;
    set->m_08 = 0;
    for (s = set->m_first; s; s = s->m_next) {
        int st;

        s->m_prev = s->m_state;
        if ((st = s->m_state)) {
            set->m_08 |= SeqStep(s);
        }
    }
    return set->m_08;
}

/* Sets the dashboard up from its definition. */
void DashboardInit(Dashboard *r, DashboardDef *def) {
    r->m_def = *def;
    r->m_34 = r->m_def.m_0A - r->m_def.m_0C;
    r->m_36 = r->m_def.m_0A - r->m_def.m_0E;
    DashboardSetRevs(r, 0);
    r->m_bar = 0;
    r->m_warn = 0;
    r->m_gear = 0;
    r->m_shift = 0;
}

void DashboardSetScale(Dashboard *r, int x, int y) {
    r->m_scaleX = x;
    r->m_scaleY = y;
}

void DashboardSetPosition(Dashboard *r, int x, int y) {
    r->m_x = x;
    r->m_y = y;
}

/* Sets the revs (4.12): the needle's angle goes from m_angle0 towards m_angle1. */
void DashboardSetRevs(Dashboard *r, int revs) {
    r->m_revs = revs;
    r->m_angle = r->m_def.m_angle0 - (r->m_def.m_angle0 - r->m_def.m_angle1) * revs / 4096;
}

/* Draws the dashboard: the lights, the bar, its frame (wide, or narrow), the
 * gear as text, and in the wide one its needle; in the narrow one, two more
 * pieces. */
void DashboardDraw(Dashboard *r, int wide) {
    int x, y;
    int h[2];
    char buf[8];

    if (wide) {
        x = 0x4C;
        y = 0xE;
    } else {
        x = 0;
        y = 0x25;
    }
    if (r->m_warn) {
        DashboardDrawSprite(r, 0x9A, 0x4C, 0x25, -1, 0x1000, 0xFF);
    }
    if (r->m_shift) {
        DashboardDrawSprite(r, 0x9A, x, y, -1, 0x1000, 0xFF);
    }
    DashboardDrawSprite(r, 0x99, 0xD, 0x25, -1, r->m_bar, 0xFFFFFF);
    sprintf(buf, D_800C498C, r->m_gear);
    D_800C885C = 4;
    D_800C885D = 0x80;
    D_800C8860 = 0xFFFFFF;
    gFontFlags = 0;
    if (gFontMode != 8 || gFontGrey) {
        gFontMode = 8;
        gFontGrey = 0;
        FontSetColour();
    }
    if (gFontColour != 0xFFFF) {
        gFontColour = 0xFFFF;
        FontSetColour();
    }
    {
        /* the font through a pointer: the original reads it there */
        int *font = &D_800CBD58;

        FontDraw((Font *)*font, buf, r->m_x + x - 2, r->m_y + y - 11, (short *)h);
    }
    if (wide) {
        DashboardDrawSprite(r, 0x9B, 0x1B, 0x12, -1, 0x1000, 0x808080);
        DashboardDrawNeedle(r);
        DashboardDrawSprite(r, 0x98, 0, 0, 0, 0x1000, 0x808080);
    } else {
        DashboardDrawSprite(r, 0x9D, 0x49, 0x24, -1, 0x1000, 0x808080);
        DashboardDrawSprite(r, 0x9D, x - 3, y - 1, -1, 0x1000, 0x808080);
        DashboardDrawSprite(r, 0x9C, 0xC, 0x24, -1, 0x1000, 0x404040);
    }
}

/* The ordering table read after the tag's store and stepped to its entry
 * after the colour's (which keeps it in $s1, saved, as the original), the
 * colour word in a local (docs/matching/issue-5-langimg-chunk04.md). */
/* Draws the needle: a quad turned by m_angle. */
void DashboardDrawNeedle(Dashboard *r) {
    int i = r->m_angle;
    i &= 0xFFF;
    int bx = (gSinCosTable[i][1] * r->m_scaleX) >> 12;
    int ax = (gSinCosTable[i][0] * r->m_scaleX) >> 12;
    int by = -((gSinCosTable[i][1] * r->m_scaleY) >> 12);
    int ay = -((gSinCosTable[i][0] * r->m_scaleY) >> 12);
    int len = (r->m_36 + (short)r->m_def.m_0E / 2) << 4;
    int tail = ((r->m_36 * 819) >> 11) << 4;
    int x1 = bx * len;
    int x2 = ax * r->m_def.m_needleWidth;
    int y1 = ay * len;
    int y2 = by * r->m_def.m_needleWidth;
    int x3 = bx * tail;
    u_long *p = (u_long *)gPacketNext;
    int x4 = ax * r->m_def.m_needleTail;
    int y3 = ay * tail;
    int y4 = by * r->m_def.m_needleTail;
    int cx = r->m_x + 0x20;
    int cy = r->m_y + 0x14;
    u_long *ot;
    u_long c = r->m_def.m_needleColor;

    p[0] = 0x05000000;
    ot = gOt;
    p[1] = c | 0x28000000;
    ot++;
    p[2] = XY(cx + ((x1 - x2 + 0x8000) >> 16), cy + ((y1 + y2 + 0x8000) >> 16));
    p[3] = XY(cx + ((x1 + x2 + 0x8000) >> 16), cy + ((y1 - y2 + 0x8000) >> 16));
    p[4] = XY(cx - ((x3 + x4 + 0x8000) >> 16), cy - ((y3 - y4 + 0x8000) >> 16));
    p[5] = XY(cx - ((x3 - x4 + 0x8000) >> 16), cy - ((y3 + y4 + 0x8000) >> 16));
    ADD_PRIM_E(ot, p);
    gPacketNext = (u8 *)(p + 6);
}

/* The links through ADD_PRIM_E (a do-while's loop weight gave the ordering
 * table the texture's register), the draw mode's two halves in locals
 * (docs/matching/issue-5-langimg-chunk04.md). */
/* Draws a texture as a sprite, its width filled to fill (4.12), then the
 * draw mode for abr (-1: opaque) and back. */
void DashboardDrawSprite(Dashboard *r, int id, int x, int y, int abr, int fill, int color) {
    u8 *t = D_800CC030[id];
    u_long *p;
    u_long *ot;
    int w;
    int h;

    if (!t) {
        return;
    }
    w = (t[0xA] - t[0] + 1) * fill >> 12;
    ot = gOt;
    ot += 1;
    p = (u_long *)gPacketNext;
    h = t[0xB] - t[1] + 1;
    p[0] = 0x04000000;
    p[1] = color | (abr < 0 ? 0x64000000 : 0x66000000);
    p[2] = XY(r->m_x + x, r->m_y + y);
    p[3] = *(u_long *)t;
    p[4] = (h << 16) + w;
    ADD_PRIM_E(ot, p);
    p += 5;
    p[0] = 0x01000000;
    {
        u_long tp = ((UiTexture *)t)->tpage & 0x1FF;
        u_long m = ((abr & 3) << 9) | 0xE1000000;
        p[1] = tp | m;
    }
    ADD_PRIM_E(ot, p);
    p += 2;
    p[0] = 0x01000000;
    p[1] = 0xE1000200;
    ADD_PRIM_E(ot, p);
    p += 2;
    gPacketNext = (u8 *)p;
}

CollPos *func_8001A62C(CollPos *p) {
    p->m_face = 0;
    p->m_04 = 0;
    return p;
}

void func_8001A63C(CollPos *p, int flags) {
    if (flags & 1) {
        __builtin_delete(p);
    }
}

/* Whether a position is in the grid and its cell is set (CollFaceInsideLocal). */
int CollFaceContains(CollFace *g, Vector3 *v) {
    SVECTOR c;

    if (!CollFaceToLocal(g, v, &c)) {
        return 0;
    }
    return CollFaceInsideLocal(g, &c, 0);
}

/* The set's grid a position is in: CollFindNearFace's, else (unless exact)
 * the first through the index, or -1. */
int CollSurfaceFindFace(CollSurface *gs, Vector3 *v, int a, int exact) {
    int r = CollFindNearFace(gs->m_faces, v, gs->m_count, (CollFace *)a);
    int x;
    int z;
    int i;

    if (r >= 0) {
        return r;
    }
    if (exact) {
        return -1;
    }
    x = (v->vx >> 12) / gs->m_cell;
    z = (v->vz >> 12) / gs->m_cell;
    i = z * gs->m_w + x;
    if (gs->m_index && i >= 0 && i < gs->m_w * gs->m_d) {
        short *c = gs->m_index[i];
        int n = c[1] - c[0] + 1;

        if (n <= 0) {
            return -1;
        }
        r = CollFacesFind(gs->m_faces + c[0], v, n, a);
        if (r >= 0) {
            r += c[0];
        }
    } else {
        r = CollFacesFind(gs->m_faces, v, gs->m_count, a);
    }
    return r;
}

/* The first of n grids a position is in, or -1. The loop as a do-while
 * under an if: as a while (k && ...), the test of k after the loop either
 * blocks the jump straight to i = -1 or is dropped on the call's exit. The
 * arguments copied to locals declared after i put the prologue in the
 * original's order. */
int CollFacesFind(CollFace *g, Vector3 *v, int n, int a) {
    int i = 0;
    CollFace *p = g;
    Vector3 *w = v;
    int k = n;
    int r;

    if (k) {
        do {
            r = CollFaceContains(p, w);
            p++;
            if (r) {
                break;
            }
            i++;
        } while (--k);
    }
    if (!k) {
        i = -1;
    }
    return i;
}

/* One exit (the early returns as gotos to the last return r), the
 * neighbours' tests as if/else and one h for both loops
 * (docs/matching/issue-5-langimg-chunk04.md). */
/* The index of the grid holding v, from base: g, one of its neighbours,
 * or one of theirs not tried yet; -1 if none. */
int CollFindNearFace(CollFace *base, Vector3 *v, int n_unused, CollFace *g) {
    CollFace *seen[14];
    Vector3 p = *v;
    int r = -1;
    int n = 0;
    int i, j, k;
    CollFace *h;

    if (!g) {
        goto done;
    }
    if (CollFaceContains(g, &p)) {
        r = g - base;
        goto done;
    }
    for (i = 0; i < 4; i++) {
        if (r != -1) {
            goto done;
        }
        if (g->m_nb[i] == -0x7FFF) {
            h = 0;
        } else {
            h = g + g->m_nb[i];
        }
        if (h && CollFaceContains(h, &p)) {
            r = h - base;
        }
    }
    if (r != -1) {
        return r;
    }
    seen[n++] = g;
    for (i = 0; i < 4; i++) {
        if (g->m_nb[i] != -0x7FFF) {
            seen[n++] = g + g->m_nb[i];
        }
    }
    for (i = 0; i < 4; i++) {
        if (r != -1) {
            goto done;
        }
        if (g->m_nb[i] == -0x7FFF) {
            h = 0;
        } else {
            h = g + g->m_nb[i];
        }
        if (!h) {
            continue;
        }
        for (j = 0; j < 4; j++) {
            CollFace *q;
            int found;

            if (r != -1) {
                break;
            }
            if (h->m_nb[j] == -0x7FFF) {
                q = 0;
            } else {
                q = h + h->m_nb[j];
            }
            if (!q) {
                continue;
            }
            found = 0;
            for (k = 0; k < n; k++) {
                if (seen[k] == q) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                continue;
            }
            seen[n++] = q;
            if (CollFaceContains(q, &p)) {
                r = q - base;
            }
        }
    }
done:
    return r;
}

#ifdef NON_MATCHING
/* Registers and scheduling (5 aligned, group D25b; 11 in group D25, 29 in group D16): the
 * background colour set first, as the original (the asm is a barrier), the table read through a
 * const alias, the light matrix's words in a block of their own (the greedy sweep's order), and
 * register pins: x, y, z in the original's $v1/$a0/$a1, s in $t0, the light's first word (s >>
 * 16, both times) in $t3, the third table word in $v0 behind a barrier, and the fourth plane's
 * bit test in r. Left: the background colour's first and third values in each other's registers
 * ($t0/$v0), and the table's la before the first index's andi. The fourth
 * plane's three moves are one asm statement, which saves a nop in the branch's delay slot */
/* Whether a cell position is inside a grid: its distances from the four
 * sides' planes (each an angle in the low 12 bits, a distance in the high
 * 16; the fourth only when its bit 15 is clear, else the third again),
 * through the GTE, stored in d when given; whether none is negative. */
// The sin/cos table read as a const array (unchanging reads, which the schedulers move
// more freely), here only: CollFaceInsideLocal's table reads interleave with the address
// arithmetic as the original's (group D16).
extern const int gSinCos04[] asm("gSinCosTable");

int CollFaceInsideLocal(CollFace *g, SVECTOR *c, int *d) {
    int p = g->m_edges[0];
    int p1 = g->m_edges[1];
    int p2 = g->m_edges[2];
    register int s asm("$8");
    int s1;
    register int s2 asm("$2"); // loaded once $v0 is free, as the original
    register int x asm("$3");
    register int y asm("$4");
    register int z asm("$5");
    int w;
    int r;

    GTE_SET_BK(p >> 16, p1 >> 16, p2 >> 16);
    s = gSinCos04[p & 0xFFF];
    s1 = gSinCos04[p1 & 0xFFF];
    {
        int l1 = (s & 0xFFFF) | (s1 & 0xFFFF0000);
        register u32 l0 asm("$11") = (u32)s >> 16;
        int l2;
        const int *q2 = &gSinCos04[p2 & 0xFFF];

        // The third word's load after the second word's and/or (which frees $v0), not up among
        // the other loads; its address computed before (group D25b).
        DELAY_SLOT_BARRIER();
        s2 = *q2;
        l2 = s1 << 16;
        GTE_SET_LIGHT(l0, l1, l2, (u32)s2 >> 16, s2);
    }
    GTE_LWC2(0, 0, c);
    GTE_LWC2(1, 4, c);
    GTE_MVMVA_LV0TR();
    p = g->m_edge3;
    s = gSinCos04[p & 0xFFF];
    GTE_GET_MAC(x, y, z);
    r = p & 0x8000; // r's register for the test: $v0, as the original
    if (!r) {
        register u32 h asm("$11") = (u32)s >> 16;

        __asm__ volatile("ctc2 %0, $8\n\tctc2 %1, $9\n\tctc2 %2, $13"
                         :
                         : "r"(h), "r"(s & 0xFFFF), "r"(p >> 16));
        GTE_MVMVA_LV0TR();
    }
    r = x | y | z;
    if (d) {
        d[0] = x;
        d[1] = y;
        d[2] = z;
    }
    GTE_MFC2(w, 25);
    r |= w;
    if (d) {
        d[3] = w;
    }
    return (u32)~r >> 31;
}

#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_04", CollFaceInsideLocal);
#endif

/* The distances of a and b from a plane (its angle in the low 12 bits,
 * its distance in the high 16), through the GTE; whether they're on
 * either side. */
// A workaround: the table's word, the operands and the results pinned to the original's registers.
// As pseudos, combine folds *(int *)b into GTE_SET_LIGHT's asm as a memory operand (loaded by
// reload, in an address register), and local alloc and sched order the rest otherwise.
int CollEdgeDistances(void *self, int *plane, SVECTOR *a, SVECTOR *b, long *d) {
    int p = *plane;
    register int sc asm("$4") = *(int *)gSinCosTable[p & 0xFFF];
    int dist = p >> 16;
    int zero = 0;
    register int da asm("$3");
    register int db asm("$4");
    int r;
    register int az asm("$2");

    do {
        GTE_SET_V0((u32)sc >> 16, sc);
    } while (0);
    GTE_SET_BK(dist, zero, dist);
    do {
        register int bw asm("$3");
        int bz;

        az = (u16)a->vz;
        bw = *(int *)b;
        bz = (int)b->vz;
        GTE_SET_LIGHT(*(int *)a, az, zero, bw, bz);
    } while (0);
    GTE_MVMVA_LV0TR();
    GTE_GET_MAC13(da, db);
    r = (u32)(da ^ db) >> 31;
    d[0] = da;
    d[1] = db;
    return r;
}

/* a over a - b, 4.12; 0 if they're equal. */
int CollEdgeRatio(void *self, int a, int b) {
    if (a == b) {
        return 0;
    }
    return (a << 12) / (a - b);
}

/* From a towards b by t (4.12). */
void CollLerp(void *self, int t, SVECTOR *a, SVECTOR *b, SVECTOR *out) {
    out->vx = a->vx + (b->vx - a->vx) * t / 4096;
    out->vy = a->vy + (b->vy - a->vy) * t / 4096;
    out->vz = a->vz + (b->vz - a->vz) * t / 4096;
}

/* Where a to b crosses the plane: a moved along it when a is behind, the
 * interpolation otherwise. The plane's angle is taken from the pointer
 * itself, as the original does. */
int CollEdgeClamp(void *self, int *plane, SVECTOR *a, SVECTOR *b, SVECTOR *out) {
    long d[2];

    CollEdgeDistances(self, plane, a, b, d);
    if (d[0] < 0) {
        int sc = *(int *)gSinCosTable[(int)plane & 0xFFF];

        out->vx = a->vx - ((d[0] * (sc >> 16)) >> 12);
        out->vy = a->vy;
        out->vz = a->vz - ((d[0] * (short)sc) >> 12);
    } else {
        CollLerp(self, CollEdgeRatio(self, d[0], d[1]), a, b, out);
    }
    return 1;
}

/* A position's cell in the grid; 0 if out of range. */
int CollFaceToLocal(CollFace *g, Vector3 *v, SVECTOR *c) {
    int x = (v->vx - g->m_x) >> 5;
    int y = (v->vy - (g->m_y >> 8)) >> 5;
    int z = (v->vz - g->m_z) >> 5;

    if ((short)x != x) {
        return 0;
    }
    if ((short)z != z) {
        return 0;
    }
    c->vx = x;
    c->vy = y;
    c->vz = z;
    return 1;
}

/* A cell's position. */
void CollFaceFromLocal(CollFace *g, SVECTOR *c, Vector3 *v) {
    int y;

    v->vx = (c->vx << 5) + g->m_x;
    y = g->m_y >> 8;
    v->vy = (c->vy << 5) + y;
    v->vz = (c->vz << 5) + g->m_z;
}

/* The floor's height under a position (24.8), from the slope of the half
 * of the cell it's in (the other half's when a second slope is set and the
 * position is past its line), and that slope's normal in n when given. */
int CollFaceHeight(CollFace *g, Vector3 *v, Vector3 *n) {
    short *b = g->m_plane2;
    short *a = g->m_plane;
    int w = g->m_split;
    int l0;
    int l1;
    int l2;
    int bk0;
    int bk1;
    int dx;
    int dz;
    int d;
    int m;
    int dy;

    if (w & 0x8000) {
        l0 = 0;
        l1 = 0;
        l2 = 0;
        bk0 = 0;
        bk1 = 0;
    } else {
        int s;

        bk0 = w >> 16;
        s = *(int *)gSinCosTable[w & 0xFFF];
        bk1 = b[3];
        l0 = (u32)s >> 16;
        l1 = (s & 0xFFFF) | (g->m_plane2[0] << 16);
        l2 = (u16)b[1] | (b[2] << 16);
    }
    {
        int c4 = a[2];
        int c7 = a[3];
        int c3 = (u16)a[0] | (a[1] << 16);

        GTE_CTC2(l0, 8);
        GTE_CTC2(l1, 9);
        GTE_CTC2(l2, 10);
        GTE_CTC2(c3, 11);
        GTE_CTC2(c4, 12);
        GTE_CTC2(bk0, 13);
        GTE_CTC2(bk1, 14);
        GTE_CTC2(c7, 15);
    }
    dx = (v->vx - g->m_x) >> 5;
    dy = 0;
    dz = (v->vz - g->m_z) >> 5;
    GTE_MTC2(dx, 9);
    GTE_MTC2(dy, 10);
    GTE_MTC2(dz, 11);
    GTE_MVMVA_LIRBK();
    do {
        GTE_GET_MAC13(d, m);
    } while (0);
    if (d > 0) {
        a = b;
        GTE_MFC2(m, 26);
    }
    if (n) {
        int x = a[0];
        x <<= 12;
        int y = a[1] << 12;
        int z = a[2] << 12;

        n->vy = y;
        n->vx = x;
        n->vz = z;
    }
    int h = m << 12;
    h = (h / a[1]) << 5;
    return (g->m_y >> 8) - h;
}

/* A position put back on the floor (CollFaceHeight's slopes): when it's
 * under the slope of the half it's in, it's moved out along that slope's
 * normal (both halves tried when the cell has two); when it's above on the
 * first try, its height is the slope's there. The result in out, the slope's
 * normal in n when given. */
void CollFacePushOut(CollFace *g, Vector3 *v, Vector3 *out, Vector3 *n) {
    short *a = g->m_plane;
    short *b = g->m_plane2;
    int w = g->m_split;
    int l0;
    int l1;
    int l2;
    int bk0;
    int bk1;
    int tries;
    int i;
    int x;
    int y;
    int z;
    int d;
    int m;

    if (w & 0x8000) {
        l0 = 0;
        l1 = 0;
        l2 = 0;
        bk0 = 0;
        bk1 = 0;
        tries = 1;
    } else {
        int s;

        bk0 = w >> 16;
        tries = 2;
        s = *(int *)gSinCosTable[w & 0xFFF];
        bk1 = b[3];
        l0 = (u32)s >> 16;
        l1 = (s & 0xFFFF) | (b[0] << 16);
        l2 = (u16)b[1] | (b[2] << 16);
    }
    {
        int c4 = a[2];
        int c7 = a[3];
        int c3 = (u16)a[0] | (a[1] << 16);

        // The light matrix as single moves (one asm with all eight inputs
        // gave c3 and c4 each other's registers), then the background colour
        GTE_CTC2(l0, 8);
        GTE_CTC2(l1, 9);
        GTE_CTC2(l2, 10);
        GTE_CTC2(c3, 11);
        GTE_CTC2(c4, 12);
        GTE_SET_BK(bk0, bk1, c7);
    }
    y = 0;
    do {
        i = tries;
    } while (0);
    x = (v->vx - g->m_x) >> 5;
    z = (v->vz - g->m_z) >> 5;
    goto test;
first:
    y = -(m << 12) / a[1];
    goto done;
    do {
        x -= (m * a[0]) >> 16;
        y -= (m * a[1]) >> 16;
        z -= (m * a[2]) >> 16;
        if (--i == 0) {
            goto done;
        }
    test:
        GTE_SET_IR(x, y, z);
        GTE_MVMVA_LIRBK();
        GTE_GET_MAC13(d, m);
        if (d > 0) {
            a = b;
            GTE_MFC2(m, 26);
        }
    } while (m < 0);
    if (tries == i) {
        goto first;
    }
done:
    out->vx = (x << 5) + g->m_x;
    {
        int gy = g->m_y >> 8;
        out->vy = (y << 5) + gy;
    }
    out->vz = (z << 5) + g->m_z;
    if (n) {
        x = a[0];
        x <<= 12;
        y = a[1];
        y <<= 12;
        z = a[2];
        z <<= 12;
        n->vx = x;
        do {
            n->vy = y;
        } while (0);
        n->vz = z;
    }
}

/* A vector copied, all three loads first. Macros, not an inline, because
 * CollPosMove's v is pinned (a workaround): passed to an inline, the pinned
 * pointer is copied into a pseudo (an `addu` to $v0) and the loop's m = 0
 * moves to its entry. The copy out of v (VECCOPYP04) takes its source
 * through a pointer of its own, as an inline's parameter, so &t->m_pos's vy
 * and vz are read off the loop's hoisted address as in the original. */
#define VECCOPY04(d, s) \
    ({ \
        int x_ = (s)->vx; \
        int y_ = (s)->vy; \
        int z_ = (s)->vz; \
        (d)->vx = x_; \
        (d)->vy = y_; \
        (d)->vz = z_; \
    })
#define VECCOPYP04(d, s) \
    ({ \
        Vector3 *s_ = (s); \
        int x_ = s_->vx; \
        int y_ = s_->vy; \
        int z_ = s_->vz; \
        (d)->vx = x_; \
        (d)->vy = y_; \
        (d)->vz = z_; \
    })

/* A position moved through the grids from the one it was in: each grid's
 * cell tested, else its nearest side crossed into the neighbour there (10
 * times at most, never back to the last two); on a side with no neighbour
 * the position is put on that side. Returns the side, or -1. When no grid
 * is found that way, the set's grid holding it.
 *
 * The blocks are in the original's order (the cell test at the loop's
 * bottom, the no-neighbour side last). The sides' loop is a do-while: as
 * a for, its entry test kept the slopes' address (sp+0x30) hoisted out of
 * the outer loop and spilled. The copy at the cell test is in the loop's
 * condition, so its &t->m_pos is the loop's hoisted one ($s3); each found
 * branch copies for itself (cross-jumping merges the stores) and the
 * lookup sets k in each branch. */
int CollPosMove(CollPos *t0, Vector3 *v0) {
    Hist04 last;
    union {
        Hist04 init;
        int dist[2];
    } u;
    SVECTOR c;
    int d[4];
    SVECTOR p;
    SVECTOR q;
    int n;
    int best;
    CollFace *cur;
    CollFace *next;
    int k;

    /* The original saves every register before copying the parameters.
     * Workarounds: the empty asm keeps memset's arguments after the saves;
     * the parameters are copied after it, t behind OPAQUE (else CSE folds
     * the copy back into the parameter, copied among the saves), v pinned
     * to the original's $s5 (as a pseudo it takes $s2 and rotates the
     * others). A pinned copy is a hard register to sched1, so t's copy, a
     * pseudo set once, goes first and memset's first argument between. */
    DELAY_SLOT_BARRIER();
    CollPos *t = t0;
    OPAQUE(t);
    register Vector3 *v asm("$21") = v0;
    {
        /* Read once: through the copy CSE no longer forwards it. */
        CollFace *f0 = t->m_face;

        u.init.m_00 = f0;
        u.init.m_04 = f0;
    }
    last = u.init;
    memset(u.dist, 0, 8);
    n = 10;
    best = 0;
    cur = t->m_face;
    if (!cur) {
        n = 0;
        goto out;
    }
    while (k = -1, CollFaceToLocal(cur, v, &c),
           !CollFaceInsideLocal(cur, &c, d) || (VECCOPY04(&t->m_pos, v), 0)) {
        int i;
        int m = 0;

        i = *(short *)&cur->m_edge3 < 0 ? 2 : 3;
        do {
            if (d[i] < m) {
                int nb = cur->m_nb[i];

                k = i;
                if (nb == -0x7FFF) {
                    next = 0;
                } else {
                    next = cur + nb;
                }
                m = d[i];
            }
        } while (--i != -1);
        if (next) {
            if (next == last.m_00) {
                if (d[k] < best) {
                    cur = next;
                }
                k = -1;
                VECCOPY04(&t->m_pos, v);
                goto out;
            }
            if (next == last.m_04) {
                if (u.dist[0] < best) {
                    if (best < d[k]) {
                        cur = next;
                    }
                } else {
                    cur = d[k] < u.dist[0] ? last.m_00 : next;
                }
                k = -1;
                VECCOPY04(&t->m_pos, v);
                goto out;
            }
            last.m_04 = last.m_00;
            last.m_00 = cur;
            u.dist[1] = u.dist[0];
            u.dist[0] = best;
            best = d[k];
            cur = next;
        } else {
            CollFaceToLocal(cur, &t->m_pos, &p);
            CollEdgeClamp(cur, &cur->m_edges[k], &p, &c, &q);
            CollFaceFromLocal(cur, &q, &t->m_pos);
            VECCOPYP04(v, &t->m_pos);
            goto out;
        }
        if (!--n) {
            goto lookup;
        }
    }
out:
    if (!n) {
        CollSurface *gs;
        CollFace *g;
        int r;

    lookup:
        g = 0;
        gs = (CollSurface *)gRace->m_C6C;
        r = CollSurfaceFindFace(gs, v, (int)t->m_face, 0);
        if (r != -1) {
            g = gs->m_faces + r;
        }
        cur = g;
        if (cur) {
            k = -1;
            t->m_face = cur;
            VECCOPY04(&t->m_pos, v);
        } else {
            k = -1;
            cur = t->m_face;
        }
    }
    t->m_face = cur;
    return k;
}

/* The track's AI entries (kind 0x44) grouped by their m_474. */
void TrackGroupAi(Track *t, CModuleMr3 *w) {
    Race *r;
    int i;
    int j;

    t->m_00 = 0;
    for (i = 0; i < 7; i++) {
        t->m_groupSize[i] = 0;
    }
    r = w->m_race;
    for (j = 0; j < 5; j++) {
        RaceEntry *e = RaceGetEntry(r, j);

        if ((e->m_flags & 0x7E) == 0x44) {
            RaceEntryX *x = e->m_bike;
            int k = x->m_474;

            t->m_groups[k][t->m_groupSize[k]] = x;
            t->m_groupSize[k]++;
        }
    }
}

/* Whether the track has its gates. */
int TrackHasGates(Track *t) {
    return t->m_lists != 0;
}

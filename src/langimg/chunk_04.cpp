#include "common.h"
#include "langimg/seq.h"
#include "langimg/race.h"
#include "langimg/ui.h"
#include "gte.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-5-langimg-chunk04.md). */

extern "C" {

// A range's definition (0x34 bytes)
struct RangeDef {
    int m_00;
    short m_04;
    short m_06; // the value at 0
    short m_08; // the value at 1 (4.12)
    u16 m_0A;
    u16 m_0C;
    u16 m_0E;
    short m_10; // the needle's width
    short m_12; // its tail
    int m_14;
    int m_18;
    int m_1C; // its colour
    int m_20[5];
};

// A range: its definition and its state
struct Range {
    RangeDef m_def;
    short m_34;
    short m_36;
    short m_38; // the position, 4.12
    short m_3A; // the value there
    short m_3C;
    short m_3E;
    short m_40;
    short m_42;
    short m_44;
    short m_46;
    s8 m_48;
    s8 m_49;
};

// What D_800C5E14 points at: 4 flags at 0xE4, one per object type
extern u8 *D_800C5E14;
extern u8 D_800C885C;  // the text's mode
extern u8 D_800C885D;  // its brightness
extern int D_800C8860; // its colour
extern int D_800C89D0;
extern u8 D_800C89D4; // the font's size
extern u8 D_800C89D5;
extern int D_800C89D8;
extern int D_800CBD58;    // the font
extern char D_800C498C[]; // "%d"
extern "C" int sprintf(char *buf, const char *fmt, ...);
void func_80080F8C(void);
void func_80080040(int font, char *s, int x, int y, int *h);
void func_80019FF8(Range *r, int wide);
void func_8001A2A0(Range *r);
void func_80019F0C(Range *r, RangeDef *def);
void func_80019FA4(Range *r, int a, int b);
void func_80019FB0(Range *r, int a, int b);
void func_80019FBC(Range *r, int pos);
void func_8001A4F0(Range *r, int id, int x, int y, int abr, int fill, int color);
extern u8 *D_800CC030[];      // the textures, by id
extern short D_800BF3A0[][2]; // sines and cosines by angle (4.12)
void func_8001A2A0(Range *r);

// A grid of 32-unit cells (0x38 bytes)
struct Grid {
    int m_x;
    int m_y; // 24.8
    int m_z;
    short m_nb[4]; // 0x0C: the neighbours, as distances (-0x7FFF: none)
    short m_14[4]; // 0x14: the floor's slope (x, y and z, and its height)
    int m_1C[3];   // 0x1C: the sides' planes (the fourth is 0x28)
    int m_28;
    int m_2C;      // 0x2C: the other half's dividing line (bit 15: none)
    short m_30[4]; // 0x30: the other half's slope
};

struct GridPair {
    int m_00;
    int m_04;
};

GridPair *func_8001A62C(GridPair *p);
void func_8001A63C(GridPair *p, int flags);
int func_8001A664(Grid *g, Vector3 *v);
int func_8001A7F4(Grid *g, Vector3 *v, int n, int a);

// A set of grids, with a coarse index of them
struct GridSet {
    short m_count;
    Grid *m_grids;
    u8 m_08[0x10];
    int m_w; // 0x18: the index's size
    int m_d;
    int m_cell;          // 0x20: an index cell's size
    short (*m_index)[2]; // 0x24: each index cell's first and last grid
};
int func_8001A6AC(GridSet *gs, Vector3 *v, int a, int exact);
int func_8001A86C(Grid *base, Vector3 *v, int n, Grid *g);
int func_8001ABBC(Grid *g, SVECTOR *c, int *d);
int func_8001AFF4(Grid *g, Vector3 *v, Vector3 *n);
void func_8001B15C(Grid *g, Vector3 *v, Vector3 *out, Vector3 *n);
int func_8001AD78(void *self, int a, int b);
int func_8001AF3C(Grid *g, Vector3 *v, SVECTOR *c);
void func_8001AFB0(Grid *g, SVECTOR *c, Vector3 *v);
int func_8001B76C(Grid *g);
void func_8001AD9C(void *self, int t, SVECTOR *a, SVECTOR *b, SVECTOR *out);
int func_8001ACE4(void *self, int *plane, SVECTOR *a, SVECTOR *b, long *d);
int func_8001AE40(void *self, int *plane, SVECTOR *a, SVECTOR *b, SVECTOR *out);

// Where a position is: its grid and the position kept in it
struct Walk04 {
    Grid *m_00;
    int m_04;
    Vector3 m_08;
};
struct Hist04 {
    Grid *m_00;
    Grid *m_04;
};
int func_8001B350(Walk04 *t, Vector3 *v);
void *memset(void *p, int c, unsigned n);

void func_8001B6B4(RaceSort *t, RaceWorld *w);
}

/* A sequence's frame: each entry's linked object applied
 * (func_80017B88), the state set while any is running, the object
 * types seen flagged in D_800C5E14; and when it has stopped, its objects
 * reset. Returns its state. */
int func_8001983C(Seq *s) {
    SeqEntry *e;
    SeqEntry *f;
    int *seen;
    int prev;
    int st;

    s->m_state = 0;
    if ((e = s->m_entries)) {
        seen = 0;
        if (D_800C5E14) {
            seen = (int *)(D_800C5E14 + 0xE4);
        }
        for (; e; e = e->m_next) {
            Cobjet *o = 0;
            int i = e->m_obj;
            CobjetList *objs = s->m_objs;
            CobjetLinkedPos *k;
            int st;
            int run;

            if (i >= 0) {
                o = objs->m_items[i];
            }
            if (!o || (o->m_04 & 0x100000) || (*(int *)e & 0xFFF000) == 0xFFF000) {
                continue;
            }
            k = (CobjetLinkedPos *)s->m_links->m_items[e->m_link];
            st = s->m_state;
            run = 0;
            if ((k->m_flags & 0xF00) || func_80017B88(o, k)) {
                run = 1;
            }
            s->m_state = st | run;
            if (seen) {
                int t = ((u32)(o->m_04 & 0xC0000000) >> 30) - 1;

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
            func_80019A98(s, 0x180000, 0);
        }
        for (f = s->m_entries; f; f = f->m_next) {
            Cobjet *o = 0;
            int i = f->m_obj;
            CobjetList *objs = s->m_objs;

            if (i >= 0) {
                o = objs->m_items[i];
            }
            if (o && !(o->m_04 & 1)) {
                func_80017A0C(o);
            }
        }
    }
    return s->m_state;
}

/* Sets and clears flags on the sequence's objects. Returns whether it has
 * entries. */
int func_80019A98(Seq *s, int set, int clear) {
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
                    o->m_04 = (o->m_04 | set) & ~clear;
                }
            }
        } while ((e = e->m_next));
    }
    return s->m_entries != 0;
}

/* Clears m_2C on the sequence's linked entries with that id (-1: all). */
void func_80019B2C(Seq *s, int id) {
    SeqEntry *e;

    if (s->m_links && (e = s->m_entries)) {
        do {
            if (e->m_link != -1) {
                CobjetLinked *x = s->m_links->m_items[e->m_link];

                if (x && (id == -1 || x->m_id == id)) {
                    x->m_2C = 0;
                }
            }
        } while ((e = e->m_next));
    }
}

/* Sets the direction of the sequence's linked entries with that id. */
void func_80019BC4(Seq *s, int dir, int id) {
    SeqEntry *e;

    if (s->m_links && (e = s->m_entries)) {
        do {
            if (e->m_link != -1) {
                CobjetLinked *x = s->m_links->m_items[e->m_link];

                if (x && (id == -1 || x->m_id == id)) {
                    int v = (dir & 0xF) << 8;

                    x->m_flags = (x->m_flags & ~0xF00) | v;
                }
            }
        } while ((e = e->m_next));
    }
}

/* The set's sequence of that name, or 0. */
Seq *func_80019C78(SeqSet *set, const char *name) {
    Seq *s = set->m_first;
    Seq *r = 0;

    if (name && *(s8 *)name && s) {
        do {
            if (!func_800A60AC(name, s->Get())) {
                r = s;
            } else {
                s = s->m_next;
            }
        } while (s && !r);
    }
    return r;
}

/* Starts a sequence (func_80019578) if it has entries; returns its count. */
int func_80019D0C(SeqSet *set, Seq *s, int a, int back, int c) {
    int r = 0;

    if (s) {
        r = s->m_count;
        if (r > 0) {
            func_80019578(s, a, back, c);
        }
    }
    return r;
}

/* Starts the set's sequence of that name. */
int func_80019D60(SeqSet *set, const char *name, int a, int back, int c) {
    return func_80019D0C(set, func_80019C78(set, name), a, back, c);
}

/* Resets the flags of the set's sequences of a mode (0: all). */
void func_80019DC0(SeqSet *set, int mode) {
    Seq *s;

    for (s = set->m_first; s; s = s->m_next) {
        if (!mode || s->m_mode == mode) {
            func_80019A98(s, 0x180000, 0);
        }
    }
}

/* A frame of the set's sequences: the stopped ones' flags cleared, the
 * running ones stepped (func_8001983C). Returns their results, or'ed. */
int func_80019E30(SeqSet *set) {
    Seq *s;

    for (s = set->m_first; s; s = s->m_next) {
        int st = s->m_state;

        if (st) {
            func_80019A98(s, 0, 0x200);
        }
    }
    set->m_0C = set->m_08;
    set->m_08 = 0;
    for (s = set->m_first; s; s = s->m_next) {
        int st;

        s->m_prev = s->m_state;
        if ((st = s->m_state)) {
            set->m_08 |= func_8001983C(s);
        }
    }
    return set->m_08;
}

/* Sets a range up from its definition. */
void func_80019F0C(Range *r, RangeDef *def) {
    r->m_def = *def;
    r->m_34 = r->m_def.m_0A - r->m_def.m_0C;
    r->m_36 = r->m_def.m_0A - r->m_def.m_0E;
    func_80019FBC(r, 0);
    r->m_44 = 0;
    r->m_48 = 0;
    r->m_46 = 0;
    r->m_49 = 0;
}

void func_80019FA4(Range *r, int a, int b) {
    r->m_40 = a;
    r->m_42 = b;
}

void func_80019FB0(Range *r, int a, int b) {
    r->m_3C = a;
    r->m_3E = b;
}

/* Moves the range to pos (4.12): its value goes from m_06 towards m_08. */
void func_80019FBC(Range *r, int pos) {
    r->m_38 = pos;
    r->m_3A = r->m_def.m_06 - (r->m_def.m_06 - r->m_def.m_08) * pos / 4096;
}

/* A range's draw: its frame (wide, or narrow), its value as text, and in
 * the wide one its needle; in the narrow one, two more pieces. */
void func_80019FF8(Range *r, int wide) {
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
    if (r->m_48) {
        func_8001A4F0(r, 0x9A, 0x4C, 0x25, -1, 0x1000, 0xFF);
    }
    if (r->m_49) {
        func_8001A4F0(r, 0x9A, x, y, -1, 0x1000, 0xFF);
    }
    func_8001A4F0(r, 0x99, 0xD, 0x25, -1, r->m_44, 0xFFFFFF);
    sprintf(buf, D_800C498C, r->m_46);
    D_800C885C = 4;
    D_800C885D = 0x80;
    D_800C8860 = 0xFFFFFF;
    D_800C89D0 = 0;
    if (D_800C89D4 != 8 || D_800C89D5) {
        D_800C89D4 = 8;
        D_800C89D5 = 0;
        func_80080F8C();
    }
    if (D_800C89D8 != 0xFFFF) {
        D_800C89D8 = 0xFFFF;
        func_80080F8C();
    }
    {
        /* the font through a pointer: the original reads it there */
        int *font = &D_800CBD58;

        func_80080040(*font, buf, r->m_3C + x - 2, r->m_3E + y - 11, h);
    }
    if (wide) {
        func_8001A4F0(r, 0x9B, 0x1B, 0x12, -1, 0x1000, 0x808080);
        func_8001A2A0(r);
        func_8001A4F0(r, 0x98, 0, 0, 0, 0x1000, 0x808080);
    } else {
        func_8001A4F0(r, 0x9D, 0x49, 0x24, -1, 0x1000, 0x808080);
        func_8001A4F0(r, 0x9D, x - 3, y - 1, -1, 0x1000, 0x808080);
        func_8001A4F0(r, 0x9C, 0xC, 0x24, -1, 0x1000, 0x404040);
    }
}

/* The ordering table read after the tag's store and stepped to its entry
 * after the colour's (which keeps it in $s1, saved, as the original), the
 * colour word in a local (docs/matching/issue-5-langimg-chunk04.md). */
/* Draws the range's needle: a quad turned by the value m_3A. */
void func_8001A2A0(Range *r) {
    int i = r->m_3A;
    i &= 0xFFF;
    int bx = (D_800BF3A0[i][1] * r->m_40) >> 12;
    int ax = (D_800BF3A0[i][0] * r->m_40) >> 12;
    int by = -((D_800BF3A0[i][1] * r->m_42) >> 12);
    int ay = -((D_800BF3A0[i][0] * r->m_42) >> 12);
    int len = (r->m_36 + (short)r->m_def.m_0E / 2) << 4;
    int tail = ((r->m_36 * 819) >> 11) << 4;
    int x1 = bx * len;
    int x2 = ax * r->m_def.m_10;
    int y1 = ay * len;
    int y2 = by * r->m_def.m_10;
    int x3 = bx * tail;
    u_long *p = (u_long *)D_800C8C70;
    int x4 = ax * r->m_def.m_12;
    int y3 = ay * tail;
    int y4 = by * r->m_def.m_12;
    int cx = r->m_3C + 0x20;
    int cy = r->m_3E + 0x14;
    u_long *ot;
    u_long c = r->m_def.m_1C;

    p[0] = 0x05000000;
    ot = D_800CBDC0;
    p[1] = c | 0x28000000;
    ot++;
    p[2] = XY(cx + ((x1 - x2 + 0x8000) >> 16), cy + ((y1 + y2 + 0x8000) >> 16));
    p[3] = XY(cx + ((x1 + x2 + 0x8000) >> 16), cy + ((y1 - y2 + 0x8000) >> 16));
    p[4] = XY(cx - ((x3 + x4 + 0x8000) >> 16), cy - ((y3 - y4 + 0x8000) >> 16));
    p[5] = XY(cx - ((x3 - x4 + 0x8000) >> 16), cy - ((y3 + y4 + 0x8000) >> 16));
    ADD_PRIM_E(ot, p);
    D_800C8C70 = (u8 *)(p + 6);
}

/* The links through ADD_PRIM_E (a do-while's loop weight gave the ordering
 * table the texture's register), the draw mode's two halves in locals
 * (docs/matching/issue-5-langimg-chunk04.md). */
/* Draws a range as a sprite, its width filled to fill (4.12), then the
 * draw mode for abr (-1: opaque) and back. */
void func_8001A4F0(Range *r, int id, int x, int y, int abr, int fill, int color) {
    u8 *t = D_800CC030[id];
    u_long *p;
    u_long *ot;
    int w;
    int h;

    if (!t) {
        return;
    }
    w = (t[0xA] - t[0] + 1) * fill >> 12;
    ot = D_800CBDC0;
    ot += 1;
    p = (u_long *)D_800C8C70;
    h = t[0xB] - t[1] + 1;
    p[0] = 0x04000000;
    p[1] = color | (abr < 0 ? 0x64000000 : 0x66000000);
    p[2] = XY(r->m_3C + x, r->m_3E + y);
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
    D_800C8C70 = (u8 *)p;
}

GridPair *func_8001A62C(GridPair *p) {
    p->m_00 = 0;
    p->m_04 = 0;
    return p;
}

void func_8001A63C(GridPair *p, int flags) {
    if (flags & 1) {
        __builtin_delete(p);
    }
}

/* Whether a position is in the grid and its cell is set (func_8001ABBC). */
int func_8001A664(Grid *g, Vector3 *v) {
    SVECTOR c;

    if (!func_8001AF3C(g, v, &c)) {
        return 0;
    }
    return func_8001ABBC(g, &c, 0);
}

/* The set's grid a position is in: func_8001A86C's, else (unless exact)
 * the first through the index, or -1. */
int func_8001A6AC(GridSet *gs, Vector3 *v, int a, int exact) {
    int r = func_8001A86C(gs->m_grids, v, gs->m_count, (Grid *)a);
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
        r = func_8001A7F4(gs->m_grids + c[0], v, n, a);
        if (r >= 0) {
            r += c[0];
        }
    } else {
        r = func_8001A7F4(gs->m_grids, v, gs->m_count, a);
    }
    return r;
}

/* The first of n grids a position is in, or -1. The loop as a do-while
 * under an if: as a while (k && ...), the test of k after the loop either
 * blocks the jump straight to i = -1 or is dropped on the call's exit. The
 * arguments copied to locals declared after i put the prologue in the
 * original's order. */
int func_8001A7F4(Grid *g, Vector3 *v, int n, int a) {
    int i = 0;
    Grid *p = g;
    Vector3 *w = v;
    int k = n;
    int r;

    if (k) {
        do {
            r = func_8001A664(p, w);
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
int func_8001A86C(Grid *base, Vector3 *v, int n_unused, Grid *g) {
    Grid *seen[14];
    Vector3 p = *v;
    int r = -1;
    int n = 0;
    int i, j, k;
    Grid *h;

    if (!g) {
        goto done;
    }
    if (func_8001A664(g, &p)) {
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
        if (h && func_8001A664(h, &p)) {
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
            Grid *q;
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
            if (func_8001A664(q, &p)) {
                r = q - base;
            }
        }
    }
done:
    return r;
}

#ifdef NON_MATCHING
/* Registers and scheduling (48 off, 35 aligned; 43 aligned before group 1x's greedy sweep): the original's same instructions, but its table loads interleaved with the address arithmetic and other registers throughout (one variable for both plane words, s and the fourth plane's word in $t2/$t0 as there). The fourth plane's three moves are one asm statement, which saves a nop in the branch's delay slot */
/* Whether a cell position is inside a grid: its distances from the four
 * sides' planes (each an angle in the low 12 bits, a distance in the high
 * 16; the fourth only when its bit 15 is clear, else the third again),
 * through the GTE, stored in d when given; whether none is negative. */
int func_8001ABBC(Grid *g, SVECTOR *c, int *d) {
    int p = g->m_1C[0];
    int p1 = g->m_1C[1];
    int p2 = g->m_1C[2];
    int s;
    int s1;
    int s2;
    int x;
    int y;
    int z;
    int w;
    int r;

    s = *(int *)D_800BF3A0[p & 0xFFF];
    GTE_SET_BK(p >> 16, p1 >> 16, p2 >> 16);
    s1 = *(int *)D_800BF3A0[p1 & 0xFFF];
    s2 = *(int *)D_800BF3A0[p2 & 0xFFF];
    GTE_SET_LIGHT((u32)s >> 16, (s & 0xFFFF) | (s1 & 0xFFFF0000), s1 << 16, (u32)s2 >> 16, s2);
    GTE_LWC2(0, 0, c);
    GTE_LWC2(1, 4, c);
    GTE_MVMVA_LV0TR();
    p = g->m_28;
    s = *(int *)D_800BF3A0[p & 0xFFF];
    GTE_GET_MAC(x, y, z);
    if (!(p & 0x8000)) {
        __asm__ volatile("ctc2 %0, $8\n\tctc2 %1, $9\n\tctc2 %2, $13"
                         :
                         : "r"((u32)s >> 16), "r"(s & 0xFFFF), "r"(p >> 16));
        GTE_MVMVA_LV0TR();
    }
    r = x | y | z;
    if (d) {
        d[0] = x;
        d[1] = y;
        do {
            d[2] = z;
        } while (0);
    }
    GTE_MFC2(w, 25);
    r |= w;
    if (d) {
        d[3] = w;
    }
    return (u32)~r >> 31;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_04", func_8001ABBC);
#endif

#ifdef NON_MATCHING
/* Scheduling and registers (20 off, 13 aligned; 28 off, 23 aligned before group 1x's greedy sweep): the operands loaded in another order
 * and d stored after the result */
/* The distances of a and b from a plane (its angle in the low 12 bits,
 * its distance in the high 16), through the GTE; whether they're on
 * either side. */
int func_8001ACE4(void *self, int *plane, SVECTOR *a, SVECTOR *b, long *d) {
    int p = *plane;
    int sc = *(int *)D_800BF3A0[p & 0xFFF];
    int dist = p >> 16;
    int zero = 0;
    int da;
    int db;
    int r;

    do {
        GTE_SET_V0((u32)sc >> 16, sc);
    } while (0);
    GTE_SET_BK(dist, zero, dist);
    do {
        GTE_SET_LIGHT(*(int *)a, (u16)a->vz, zero, *(int *)b, (int)b->vz);
    } while (0);
    GTE_MVMVA_LV0TR();
    GTE_GET_MAC13(da, db);
    r = (u32)(da ^ db) >> 31;
    d[0] = da;
    d[1] = db;
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_04", func_8001ACE4);
#endif

/* a over a - b, 4.12; 0 if they're equal. */
int func_8001AD78(void *self, int a, int b) {
    if (a == b) {
        return 0;
    }
    return (a << 12) / (a - b);
}

/* From a towards b by t (4.12). */
void func_8001AD9C(void *self, int t, SVECTOR *a, SVECTOR *b, SVECTOR *out) {
    out->vx = a->vx + (b->vx - a->vx) * t / 4096;
    out->vy = a->vy + (b->vy - a->vy) * t / 4096;
    out->vz = a->vz + (b->vz - a->vz) * t / 4096;
}

/* Where a to b crosses the plane: a moved along it when a is behind, the
 * interpolation otherwise. The plane's angle is taken from the pointer
 * itself, as the original does. */
int func_8001AE40(void *self, int *plane, SVECTOR *a, SVECTOR *b, SVECTOR *out) {
    long d[2];

    func_8001ACE4(self, plane, a, b, d);
    if (d[0] < 0) {
        int sc = *(int *)D_800BF3A0[(int)plane & 0xFFF];

        out->vx = a->vx - ((d[0] * (sc >> 16)) >> 12);
        out->vy = a->vy;
        out->vz = a->vz - ((d[0] * (short)sc) >> 12);
    } else {
        func_8001AD9C(self, func_8001AD78(self, d[0], d[1]), a, b, out);
    }
    return 1;
}

/* A position's cell in the grid; 0 if out of range. */
int func_8001AF3C(Grid *g, Vector3 *v, SVECTOR *c) {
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
void func_8001AFB0(Grid *g, SVECTOR *c, Vector3 *v) {
    int y;

    v->vx = (c->vx << 5) + g->m_x;
    y = g->m_y >> 8;
    v->vy = (c->vy << 5) + y;
    v->vz = (c->vz << 5) + g->m_z;
}

#ifdef NON_MATCHING
/* Registers and scheduling (30 off, 23 aligned; 36 off, 29 aligned before group 1x's greedy sweep): the original computes all eight of the light matrix's and background colour's words before the eight ctc2s, so the arms' values keep off $v0-$a1; here, with one ctc2 per asm, the words of the slope are built between the first three moves and the arms' l0-l2 take $t0, $t2 and $v0. One asm for all eight, or (int) casts to load them early, run out of registers (a saved $s0) */
/* The floor's height under a position (24.8), from the slope of the half
 * of the cell it's in (the other half's when a second slope is set and the
 * position is past its line), and that slope's normal in n when given. */
int func_8001AFF4(Grid *g, Vector3 *v, Vector3 *n) {
    short *a = g->m_14;
    short *b = g->m_30;
    int w = g->m_2C;
    int l0;
    int l1;
    int l2;
    int bk0;
    int bk1;
    int dx;
    int dz;
    int d;
    int m;

    if (w & 0x8000) {
        do {
            l0 = 0;
        } while (0);
        l1 = 0;
        l2 = 0;
        do {
            bk0 = 0;
        } while (0);
        bk1 = 0;
    } else {
        int s;

        bk0 = w >> 16;
        s = *(int *)D_800BF3A0[w & 0xFFF];
        bk1 = b[3];
        l0 = (u32)s >> 16;
        l1 = (s & 0xFFFF) | (b[0] << 16);
        l2 = (u16)b[1] | (b[2] << 16);
    }
    {
        int a2 = a[2];
        int a3 = a[3];

        GTE_CTC2(l0, 8);
        GTE_CTC2(l1, 9);
        GTE_CTC2(l2, 10);
        GTE_CTC2((u16)a[0] | (a[1] << 16), 11);
        GTE_CTC2(a2, 12);
        GTE_CTC2(bk0, 13);
        GTE_CTC2(bk1, 14);
        GTE_CTC2(a3, 15);
    }
    dx = (v->vx - g->m_x) >> 5;
    dz = (v->vz - g->m_z) >> 5;
    GTE_SET_IR(dx, 0, dz);
    GTE_MVMVA_LIRBK();
    do {
        GTE_GET_MAC13(d, m);
    } while (0);
    if (d > 0) {
        do {
            a = b;
        } while (0);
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
    return (g->m_y >> 8) - (((m << 12) / a[1]) << 5);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_04", func_8001AFF4);
#endif

#ifdef NON_MATCHING
/* Registers (10 off, 6 aligned; 15 and 11 before group 1y, 123 before the greedy sweeps of wave
 * 4): the original's shape (the loop entered at its test, the first try's height placed before the
 * loop body; the eight ctc2s as one statement). The floor's height in a variable of its own gives
 * out->vy's sum the original's $v0. Left: the zeroed lights in another order (bk1 is zeroed second
 * here: zeroed last, as the original, its live range shrinks below l0's and the two swap $t2 and
 * $t3) and the light colour's words ($v1, $a0, $a1 in the original; c4 has the shortest life and
 * takes $v1 in local alloc whatever their order). */
/* A position put back on the floor (func_8001AFF4's slopes): when it's
 * under the slope of the half it's in, it's moved out along that slope's
 * normal (both halves tried when the cell has two); when it's above on the
 * first try, its height is the slope's there. The result in out, the slope's
 * normal in n when given. */
void func_8001B15C(Grid *g, Vector3 *v, Vector3 *out, Vector3 *n) {
    short *a = g->m_14;
    short *b = g->m_30;
    int w = g->m_2C;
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
        bk1 = 0;
        l1 = 0;
        l2 = 0;
        bk0 = 0;
        tries = 1;
    } else {
        int s;

        bk0 = w >> 16;
        tries = 2;
        s = *(int *)D_800BF3A0[w & 0xFFF];
        bk1 = b[3];
        l0 = (u32)s >> 16;
        l1 = (s & 0xFFFF) | (b[0] << 16);
        l2 = (u16)b[1] | (b[2] << 16);
    }
    {
        int c7 = a[3];
        int c4 = a[2];
        int c3 = (u16)a[0] | (a[1] << 16);

        GTE_SET_LIGHT_BK(l0, l1, l2, c3, c4, bk0, bk1, c7);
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
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_04", func_8001B15C);
#endif

static inline void VecCopyL04(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* A position moved through the grids from the one it was in: each grid's
 * cell tested, else its nearest side crossed into the neighbour there (10
 * times at most, never back to the last two); on a side with no neighbour
 * the position is put on that side. Returns the side, or -1. When no grid
 * is found that way, the set's grid holding it. */
#ifdef NON_MATCHING
/* The blocks are in the original's order (the cell test at the loop's
 * bottom, the no-neighbour side last). The sides' loop is a do-while: as
 * a for, its entry test kept the slopes' address (sp+0x30) hoisted out of
 * the outer loop and spilled. The copy at the cell test is in the loop's
 * condition, so its &t->m_08 is the loop's hoisted one ($s3) as in the
 * original; each found branch copies for itself (cross-jumping merges the
 * stores) and the lookup sets k in each branch, which put t in $s6 and k
 * above the hoisted address. Left (15 off, 7 aligned): the prologue. The
 * original saves every register before copying the parameters; here the
 * copies and memset's arguments are scheduled among the saves. */
int func_8001B350(Walk04 *t, Vector3 *v) {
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
    Grid *cur;
    Grid *next;
    int k;

    u.init.m_00 = t->m_00;
    u.init.m_04 = t->m_00;
    last = u.init;
    memset(u.dist, 0, 8);
    n = 10;
    best = 0;
    cur = t->m_00;
    if (!cur) {
        n = 0;
        goto out;
    }
    while (k = -1, func_8001AF3C(cur, v, &c),
           !func_8001ABBC(cur, &c, d) || (VecCopyL04(&t->m_08, v), 0)) {
        int i;
        int m = 0;

        i = *(short *)&cur->m_28 < 0 ? 2 : 3;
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
                VecCopyL04(&t->m_08, v);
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
                VecCopyL04(&t->m_08, v);
                goto out;
            }
            last.m_04 = last.m_00;
            last.m_00 = cur;
            u.dist[1] = u.dist[0];
            u.dist[0] = best;
            best = d[k];
            cur = next;
        } else {
            func_8001AF3C(cur, &t->m_08, &p);
            func_8001AE40(cur, &cur->m_1C[k], &p, &c, &q);
            func_8001AFB0(cur, &q, &t->m_08);
            VecCopyL04(v, &t->m_08);
            goto out;
        }
        if (!--n) {
            goto lookup;
        }
    }
out:
    if (!n) {
        GridSet *gs;
        Grid *g;
        int r;

    lookup:
        g = 0;
        gs = *(GridSet **)(D_800C5E14 + 0xC6C);
        r = func_8001A6AC(gs, v, (int)t->m_00, 0);
        if (r != -1) {
            g = gs->m_grids + r;
        }
        cur = g;
        if (cur) {
            k = -1;
            t->m_00 = cur;
            VecCopyL04(&t->m_08, v);
        } else {
            k = -1;
            cur = t->m_00;
        }
    }
    t->m_00 = cur;
    return k;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_04", func_8001B350);
#endif

/* Sorts the race's entries of kind 0x44 by their m_474. */
void func_8001B6B4(RaceSort *t, RaceWorld *w) {
    Race *r;
    int i;
    int j;

    t->m_00 = 0;
    for (i = 0; i < 7; i++) {
        t->m_count[i] = 0;
    }
    r = w->m_race;
    for (j = 0; j < 5; j++) {
        RaceEntry *e = RaceGetEntry(r, j);

        if ((e->m_flags & 0x7E) == 0x44) {
            RaceEntryX *x = e->m_30;
            int k = x->m_474;

            t->m_by[k][t->m_count[k]] = x;
            t->m_count[k]++;
        }
    }
}

int func_8001B76C(Grid *g) {
    return g->m_28 != 0;
}

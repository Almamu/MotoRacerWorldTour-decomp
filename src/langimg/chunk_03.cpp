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
#include "langimg/mr3.h"
#include "langimg/collision.h"
#include "langimg/dashboard.h"
#include "langimg/frustum.h"
#include "langimg/bike.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/race.h"
#include "langimg/motobase.h"
#include "langimg/particle.h"
#include "langimg/timer.h"
#include "langimg/loading.h"
#include "langimg/sprite.h"

/* One file of the original (docs/source_files.md): the texts, the sequences,
 * the dashboard, the collisions, the track and the frustum, from
 * CobjetTextAlign to FrustumStaticInit, its static initializer (the old
 * chunk_03's tail, chunk_04, chunk_05 and chunk_06's head; each family runs
 * across the old 8 KB cuts: SeqStart/SeqStep, TrackHasGates/TrackReset,
 * FrustumSetView/FrustumSetup). GCC 2.91.66, -G8, split addresses,
 * -fmove-all-movables -fwritable-strings. chunk_03's head, to MatRotationSV,
 * is the Cobjet file's (chunk_02d). (docs/matching/issue-4-langimg-chunk03.md) */

extern "C" {
// Selects the display's screen i (its vtable's entry 14, DisplaySelectScreen)
#define DISPLAY_SELECT(d, i) \
    do { \
        DisplayVtEntry *_vt = (d)->m_vt; \
        _vt[14].m_func((char *)(d) + _vt[14].m_delta, i); \
    } while (0)

extern void *gTexts; // the texts
/* A blink timer: the first of this file's data (0x800C4988). The vtables of
 * the classes before CobjetStaticInit come before it and end their file, so
 * the text code from CobjetTextAlign on is another file's, and this its. */
int D_800C4988 = 1;
void *TextsGet(void *texts, int id);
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
                        text = TextsGet(gTexts, ((short *)prim)[4]);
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
 * corners' x - 1 in a temporary of each case, and gSpriteLevel stored in both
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
            gSpriteMode = 8;
            gSpriteLevel = 0x80;
        } else {
            gSpriteMode = (((prim[0] << 10) >> 29) - 1) | 0xC;
            gSpriteLevel = 0x80;
        }
        c = (u8 *)&page;
        c[0] >>= 1;
        c[1] >>= 1;
        c[2] >>= 1;
        c[3] >>= 1;
        gSpriteColour = page;
        align = CobjetTextAlign(prim);
        if (!(prim[0] & 7)) {
            UiTexture *t = (UiTexture *)prim[2];

            if (t) {
                SpriteDraw(t, align, x, y);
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

/* The old chunk_04, from SeqStep: the sequences, the dashboard, the collisions and the track's
 * first functions. (docs/matching/issue-5-langimg-chunk04.md) */

extern "C" {

extern int D_800CBD58; // the font
extern "C" int sprintf(char *buf, const char *fmt, ...);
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
    sprintf(buf, "%01i", r->m_gear);
    gSpriteMode = 4;
    gSpriteLevel = 0x80;
    gSpriteColour = 0xFFFFFF;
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
    u8 *t = (u8 *)gVrmTable[id];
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

CollPos *CollPosInit(CollPos *p) {
    p->m_face = 0;
    p->m_lastFace = 0;
    return p;
}

void CollPosDelete(CollPos *p, int flags) {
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

/* Whether a cell position is inside a grid: its distances from the four
 * sides' planes (each an angle in the low 12 bits, a distance in the high
 * 16; the fourth only when its bit 15 is clear, else the third again),
 * through the GTE, stored in d when given; whether none is negative. */
// The sin/cos table read as a const array (unchanging reads, which the schedulers move
// more freely), here only: CollFaceInsideLocal's table reads interleave with the address
// arithmetic as the original's (group D16).
extern const int gSinCos04[] asm("gSinCosTable");

// Workarounds (group D40), on top of the pins below (s in $t0, the light's first word in $t3,
// the third table word in $v0 behind a barrier, the fourth plane's bit test in r):
// - the background colour's first and third values pinned to the original's $v0 and $t0, the
//   third after a do-while: a pinned set isn't raised in sched1 and would go up to the top,
//   and the loop note makes it a barrier, so it follows the other two as the original's;
// - the first table index pinned to $v0: its andi then keeps its source place, before the
//   table's la, and the pin's register isn't closed by the colour's widened life.
int CollFaceInsideLocal(CollFace *g, SVECTOR *c, int *d) {
    int p = g->m_edges[0];
    int p1 = g->m_edges[1];
    int p2 = g->m_edges[2];
    register int s asm("$8");
    int s1;
    register int s2 asm("$2"); // loaded once $v0 is free, as the original
    int x, y, z;
    int w;
    int r;

    {
        register int c0 asm("$2") = p >> 16;
        int c1 = p1 >> 16;

        do {
        } while (0);
        register int c2 asm("$8") = p2 >> 16;

        GTE_SET_BK(c0, c1, c2);
    }
    {
        register int k asm("$2") = p & 0xFFF;

        s = gSinCos04[k];
    }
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
            MotoAi *x = (MotoAi *)e->m_bike;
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

/* The old chunk_05, from TrackReset: the track and the frustum's first functions.
 * (docs/matching/issue-6-langimg-chunk05.md) */

static inline void VecZero(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

static inline void VecCopy(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

extern "C" {
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
extern int gGameTrack;
int abs(int x);
}

/* Sorts the race's entries of kind 0x44 by their m_474, and resets the
 * rest. */
void TrackReset(Track *t, CModuleMr3 *w) {
    int count[7];
    Race *r;
    int i;
    int j;

    for (i = 0; i < 7; i++) {
        count[i] = 0;
    }
    r = w->m_race;
    for (j = 0; j < 5; j++) {
        RaceEntry *e = RaceGetEntry(r, j);

        if ((e->m_flags & 0x7E) == 0x44) {
            MotoAi *x = (MotoAi *)e->m_bike;
            int k = x->m_474;

            t->m_groups[k][count[k]] = x;
            count[k]++;
        }
    }
    t->m_74 = 0;
    t->m_78 = 0;
    t->m_playerPlace = 7;
    t->m_80 = -1;
    t->m_88 = 0;
    t->m_84 = -1;
    t->m_180 = 0x12345678;
}

/* The race state's frame: the entries stepped, the places sorted, and the
 * ring's vectors reset. */
void TrackUpdate(Track *t, CModuleMr3 *w) {
    RaceEntry *e;
    int i;

    if (!t->m_enabled) {
        return;
    }
    TrackLinkRing(t, w);
    e = w->m_race->m_entries;
    t->m_80 = -1;
    for (i = 0; i < 5; i++, e++) {
        int on = e->m_bits.m_racing;

        if (on) {
            TrackPlaceBike(t, i, w, 0);
        }
    }
    TrackGroupBehind(t, t->m_74);
    TrackRankGroups(t);
    D_800CB42C = 0;
    e = t->m_74;
    if (e->m_bike->m_1B4.m_next) {
        do {
            MotoBase *x = e->m_bike;

            VecZero(&x->m_174);
            VecZero(&x->m_18C);
            VecZero(&x->m_180);
            e = x->m_1B4.m_next;
            x->m_198 = 0x1000;
        } while (e != t->m_74);
    }
}

/* An entry's place on the track stepped (docs/matching/issue-6-langimg-
 * chunk05.md): the planes across the points behind and ahead of it (their
 * headings) moved back or on until it's between them, its distance along
 * the lap interpolated between theirs, its neighbours by place, and for the
 * player's kind the rival ahead and the last lap's flag. Not yet placed:
 * the nearest point found over the whole track, then stepped again. The
 * walks name the planes by the entry's fields (&p->m_n1), which the loop
 * hoists and CSE turns into copies of the outer pointers; every plane,
 * the search's included, is made by PlaneOf with the point's address
 * written in the call. n2 is set again (&p->m_n2) just before the second
 * walk's test: the walk's hoisted &p->m_n2 is then a copy of n2's register,
 * as the original's, not p + 0x2C again. The track is `Track *const t`
 * (as a method's `this` would be): its stack slot is then unchanging, so
 * stores through pointers don't kill a reload of it (sched2 lifts the
 * reloads above them, and post-reload CSE copies $t2 for the rival's
 * call). */
// The plane through a track point, across its heading: its normal and distance
// An entry by its index, or none: as RaceGetEntry, with the null set first
static inline RaceEntry *EntryAt(Race *r, int i) {
    RaceEntry *e = 0;

    if (i >= 0) {
        e = &r->m_entries[i];
    }
    return e;
}

static inline int PlaneOf(Vector3 *n, TrackGate *q) {
    n->vx = gSinCosTable[q->m_heading & 0xFFF][1];
    n->vy = 0;
    n->vz = gSinCosTable[q->m_heading & 0xFFF][0];
    return -VecDotFix(n, &q->m_pos);
}

void TrackPlaceBike(Track *const t, int i, CModuleMr3 *w, int again) {
    Race *r0 = w->m_race;
    RaceEntry *e = 0;

    if (i >= 0) {
        e = &r0->m_entries[i];
    }

    if (!t->m_enabled) {
        return;
    }
    {
        MotoBase *x = e->m_bike;
        RacePos *p = &x->m_1B4;
        Vector3 *pos = &x->m_pos;

        if (p->m_placed) {
            Vector3 *n1 = &x->m_1B4.m_n1;
            TrackGateList *s1 = &t->m_lists[p->m_sec1];
            TrackGateList *s2 = &t->m_lists[p->m_sec2];
            Vector3 *n2;

            p->m_s1 = p->m_d1 + VecDotFix(n1, pos);
            n2 = &p->m_n2;
            while (p->m_s1 < 0) {
                VecCopyL(&p->m_n2, &p->m_n1);
                p->m_d2 = p->m_d1;
                p->m_pt2 = p->m_pt1;
                p->m_sec2 = p->m_sec1;
                if (--p->m_pt1 < 0) {
                    if (p->m_sec1) {
                        p->m_pt1 = 0;
                        break;
                    }
                    p->m_pt1 = s1->m_count - 1;
                }
                p->m_d1 = PlaneOf(&p->m_n1, &s1->m_gates[p->m_pt1]);
                p->m_s1 = p->m_d1 + VecDotFix(&p->m_n1, pos);
            }
            n2 = &p->m_n2;
            p->m_s2 = -(p->m_d2 + VecDotFix(n2, pos));
            while (p->m_s2 <= 0) {
                Vector3 *m1 = &p->m_n1;
                int k = -1;

                VecCopyL(m1, &p->m_n2);
                p->m_d1 = p->m_d2;
                p->m_sec1 = p->m_sec2;
                p->m_pt1 = p->m_pt2;
                p->m_pt2++;
                if (p->m_sec1 == 1 && (e->m_flags << 26 >> 27) == 1) {
                    int lim = -1;

                    if (gGameTrack == 2 || gGameTrack == 0) {
                        lim = 29;
                    } else if (gGameTrack == 4) {
                        lim = 19;
                    }
                    if (lim != -1 && p->m_pt2 >= lim) {
                        if (gGameTrack == 2) {
                            k = 0xE8;
                        } else if (gGameTrack == 0) {
                            k = 0x46;
                        } else if (gGameTrack == 4) {
                            k = 0x1CD;
                        }
                    }
                }
                if (p->m_pt2 >= s2->m_count || k != -1) {
                    if (!p->m_sec2) {
                        p->m_pt2 = 0;
                    } else {
                        if (k != -1) {
                            p->m_pt2 = k;
                        } else {
                            p->m_pt2 = s2->m_rejoin;
                        }
                        p->m_sec2 = 0;
                        p->m_sec1 = 0;
                        if ((p->m_pt1 = p->m_pt2 - 1) < 0) {
                            p->m_pt1 = t->m_lists->m_count - 1;
                        }
                        p->m_d1 = PlaneOf(&p->m_n1, &t->m_lists[p->m_sec1].m_gates[p->m_pt1]);
                    }
                }
                s2 = &t->m_lists[p->m_sec2];
                s1 = &t->m_lists[p->m_sec1];
                p->m_d2 = PlaneOf(&p->m_n2, &s2->m_gates[p->m_pt2]);
                p->m_s2 = -(p->m_d2 + VecDotFix(&p->m_n2, pos));
                p->m_s1 = p->m_d1 + VecDotFix(m1, pos);
            }
            {
                int d;
                Race *r;
                int j;

                p->m_dist = s1->m_gates[p->m_pt1].m_dist;
                d = t->m_lists[p->m_sec2].m_gates[p->m_pt2].m_dist - p->m_dist;
                if (d < 0) {
                    d += t->m_lapLength;
                }
                if (!d) {
                    p->m_frac = 0;
                } else {
                    p->m_frac = (p->m_s1 << 12) / (p->m_s1 + p->m_s2);
                }
                p->m_dist += d * p->m_frac >> 12;
                r = w->m_race;
                j = r->m_placeOf[i];
                p->m_place = j;
                j++;
                if (j >= r->m_16) {
                    p->m_behind = 0;
                } else {
                    p->m_behind = EntryAt(r, r->m_byPlace[j]);
                }
                j -= 2;
                if (j < 0) {
                    p->m_ahead = 0;
                } else {
                    p->m_ahead = EntryAt(r, r->m_byPlace[j]);
                }
                if ((e->m_flags << 26 >> 27) == 1) {
                    RaceEntry *o;

                    t->m_74 = e;
                    t->m_playerPlace = ++j;
                    o = p->m_ahead;
                    if (o && (o->m_flags << 26 >> 27) == 2) {
                        MotoAi *ox = (MotoAi *)o->m_bike;
                        int kk = ox->m_474;

                        if (t->m_78 != kk) {
                            if (abs(TrackGap(t, p, &ox->m_1B4)) < t->m_rivalRange &&
                                t->m_84 != kk) {
                                t->m_80 = kk;
                                t->m_84 = kk;
                            }
                        } else {
                            t->m_84 = -1;
                        }
                    }
                    if (e->m_lap != -1) {
                        t->m_88 = 0;
                        if ((u32)e->m_lap >= (u32)(r->m_laps - 1) && e->m_10 > 0xE66666) {
                            t->m_88 = 1;
                        }
                    }
                }
            }
        } else if (TrackHasGates(t)) {
            int bs = -1;
            int bp = -1;
            int best = 0x7FFFFFFF;
            int si;

            for (si = 0; si < t->m_listCount; si++) {
                int pi;

                for (pi = 0; pi < t->m_lists[si].m_count; pi++) {
                    Vector3 n;
                    int dd;

                    dd = PlaneOf(&n, &t->m_lists[si].m_gates[pi]);
                    if (VecDotFix(&n, pos) + dd >= 0) {
                        Vector3 d;
                        int l;

                        VecSubTo(&d, pos, &t->m_lists[si].m_gates[pi].m_pos);
                        l = VecLength(&d);
                        if (l < best) {
                            bs = si;
                            bp = pi;
                            best = l;
                        }
                    }
                }
            }
            p->m_sec1 = bs;
            p->m_pt1 = bp;
            p->m_d1 = PlaneOf(&p->m_n1, &t->m_lists[bs].m_gates[bp]);
            p->m_pt2 = p->m_pt1 + 1;
            p->m_sec2 = p->m_sec1;
            if (p->m_pt2 >= t->m_lists[p->m_sec2].m_count) {
                if (!p->m_sec2) {
                    p->m_pt2 = 0;
                } else {
                    p->m_pt2 = t->m_lists[p->m_sec2].m_rejoin;
                    p->m_sec2 = 0;
                }
            }
            p->m_d2 = PlaneOf(&p->m_n2, &t->m_lists[p->m_sec2].m_gates[p->m_pt2]);
            p->m_placed = 1;
            TrackPlaceBike(t, i, w, again);
        }
        if (again) {
            e->m_bike->m_1B4.m_lastDist = e->m_bike->m_1B4.m_dist;
        }
    }
}

/* The point after p of section s, wrapping to the section's rejoin point
 * of section 0 (TrackSeek finds it the same way). */
static inline void TrackNext05(Track *t, int *s, int *p) {
    (*p)++;
    if (*p >= t->m_lists[*s].m_count) {
        *p = 0;
        if (*s) {
            *p = t->m_lists[*s].m_rejoin;
            *s = 0;
        }
    }
}

static inline int In05(Track *t, TrackGateList *tab, int s, int p, int to) {
    // The entry as an integer sum with the index first: the original's addu has the scaled index
    // as its first operand
    TrackGateList *e = (TrackGateList *)(s * 20 + (int)tab);
    int ns = s;
    int a = e->m_gates[p].m_dist;

    if (to >= a) {
        int np = p + 1;
        int b;

        if (np >= e->m_count) {
            np = 0;
            if (s) {
                np = e->m_rejoin;
                ns = 0;
            }
        }
        b = tab[ns].m_gates[np].m_dist;
        if (b < a) {
            b += t->m_lapLength;
        }
        return to < b;
    }
    return 0;
}

/* A lane's position and direction at distance to along the track: *sec and *pt walked forward
 * (or back) from distance from until to falls between a point and the next, the fraction
 * between them, then the positions at the previous point, this one and the one after next
 * (TrackLinePos), the direction between the last two normalised. */
void TrackSeek(Track *t, int from, int to, Vector3 *pos, Vector3 *dir, int *sec, int *pt,
               int lane) {
    TrackGateList *tab;
    int s, p, a, b, f;
    register int ns asm("$16"); // the original's $s0 (as a pseudo it ranks below np and the rest)
    int np;
    Vector3 tmp;

    // Each search tests the point through In05 given the lists as read there; the table is the
    // last search's read (tab set after each loop: CSE then reuses the loop's load, where a table
    // set in the loop's condition is copied for In05 in the first search)
    if (to - from > 0) {
        s = *sec;
        while (p = *pt, !In05(t, t->m_lists, s, p, to)) {
            *pt = p + 1;
            s = *sec;
            if (p + 1 >= t->m_lists[s].m_count) {
                if (!s) {
                    *pt = 0;
                    s = *sec;
                } else {
                    *pt = t->m_lists[s].m_rejoin;
                    *sec = 0;
                    s = 0;
                }
            }
        }
        tab = t->m_lists;
    } else {
        while (s = *sec, p = *pt, !In05(t, t->m_lists, s, p, to)) {
            *pt = p - 1;
            if (p - 1 < 0 && !*sec) {
                *pt = t->m_lists[0].m_count - 1;
            }
        }
        tab = t->m_lists;
    }
    ns = s;
    {
        TrackGateList *e = (TrackGateList *)(ns * 20 + (int)t->m_lists);
        register int c asm("$3") = e->m_count; // the original's $v1, the address keeping $v0

        // ns given a new value once its count is read: GCSE's PRE no longer keeps ns * 4 from
        // the test for the read after the wrap (the original computes it again there, in the
        // count test's delay slot). After the wrap instead, the asm would start the join and
        // reorg couldn't fill that slot from it.
        OPAQUE(ns);
        np = p + 1;
        if (np >= c) {
            np = 0;
            if (ns) {
                np = e->m_rejoin;
                ns = 0;
            }
        }
    }
    b = tab[ns].m_gates[np].m_dist;
    a = tab[s].m_gates[p].m_dist;
    if (b < a) {
        b += t->m_lapLength;
    }
    {
        int d = b - a;

        f = ((to - a) << 12) / d;
    }
    TrackLinePos(t, pos, s, p, lane, f, 0);
    {
        int pp = *pt;
        int ps = *sec;

        pp--;

        if (pp < 0 && !ps) {
            pp = t->m_lists[0].m_count - 1;
        }
        TrackLinePos(t, &tmp, ps, pp, lane, f, 0);
    }
    s = ns;
    p = np;
    TrackNext05(t, &s, &p);
    TrackLinePos(t, dir, s, p, lane, f, 0);
    VecSub(dir, &tmp);
    VecNormalize(dir);
}

/* A position on the track: between point pt of section sec and the next
 * one (frac in 4.12), across in lane by its interpolated width along the
 * line's normal on the ground; that normal in dir if asked. The width is
 * set twice (`w = w1 << 9;` among the first heading's statements, `w -=
 * w0 << 9;` after r1.vy's): set once, the shift was tied to the byte's
 * $a1 (group D51). */
void TrackLinePos(Track *t, Vector3 *out, int sec, int pt, int lane, int frac, Vector3 *dir) {
    TrackGateList *a;
    TrackGateList *b;
    int ns = sec;
    int np = pt;
    int w0, w1, w;
    Vector3 r1, r2, q;

    TrackNext05(t, &ns, &np);
    a = (TrackGateList *)(sec * 20 + (int)t->m_lists);
    w0 = a->m_lines[lane][pt].m_offset;
    b = (TrackGateList *)(ns * 20 + (int)t->m_lists);
    w1 = b->m_lines[lane][np].m_offset;
    w = w1 << 9;
    r1.vx = gSinCosTable[a->m_gates[pt].m_heading & 0xFFF][1];
    r1.vy = 0;
    w -= w0 << 9;
    r1.vz = gSinCosTable[a->m_gates[pt].m_heading & 0xFFF][0];
    r2.vx = gSinCosTable[b->m_gates[np].m_heading & 0xFFF][1];
    r2.vy = 0;
    r2.vz = gSinCosTable[b->m_gates[np].m_heading & 0xFFF][0];
    w *= frac;
    w >>= 12;
    w += w0 << 9;
    VecSub(&r2, &r1);
    VecMul(&r2, frac);
    VecShr(&r2, 12);
    VecAdd(&r2, &r1);
    VecNormalize(&r2);
    r1.vx = r2.vz;
    r1.vz = -r2.vx;
    if (dir) {
        VecCopy(dir, &r1);
    }
    VecMul(&r1, w);
    VecShr(&r1, 12);
    q = t->m_lists[sec].m_gates[pt].m_pos;
    VecCopyL(out, &t->m_lists[ns].m_gates[np].m_pos);
    VecSub(out, &q);
    VecMul(out, frac);
    VecShr(out, 12);
    VecAdd(out, &q);
    VecAdd(out, &r1);
}

/* The highest kind index along an entry's chain, of the entries of kind 2. */
void TrackGroupBehind(Track *t, RaceEntry *e) {
    RaceEntry *x;

    t->m_78 = 0;
    for (x = e->m_bike->m_1B4.m_behind; x; x = x->m_bike->m_1B4.m_behind) {
        int k = x->m_bits.m_kind;

        if (k == 2 && t->m_78 < ((MotoAi *)x->m_bike)->m_474) {
            t->m_78 = ((MotoAi *)x->m_bike)->m_474;
        }
    }
}

/* Links the racing entries into a ring by distance; returns the one
 * behind the biggest gap. */
RaceEntry *TrackLinkRing(Track *t, CModuleMr3 *w) {
    RaceEntry *list[5];
    RaceEntry *e;
    RaceEntry *r;
    int n = 0;
    int k;
    int i;
    int j;
    int last;

    e = w->m_race->m_entries;
    for (k = 0; k < 5; k++, e++) {
        int on = e->m_bits.m_racing;

        if (on) {
            list[n++] = e;
        }
    }
    last = n - 1;
    for (j = last; j > 0; j--) {
        RacePos *p = &list[0]->m_bike->m_1B4;

        for (i = 0; i < j; i++) {
            RacePos *q = p;

            p = &list[i + 1]->m_bike->m_1B4;
            if (q->m_dist > p->m_dist) {
                RaceEntry *tmp = list[i];

                list[i] = list[i + 1];
                list[i + 1] = tmp;
                p = q;
            }
        }
    }
    for (j = 1; j < last; j++) {
        MotoBase *x = list[j]->m_bike;

        x->m_1B4.m_next = list[j + 1];
        x->m_1B4.m_prev = list[j - 1];
    }
    if (n >= 2) {
        int gap;
        int best;
        int now;

        MotoBase *xl = list[last]->m_bike;
        MotoBase *x0 = list[0]->m_bike;

        xl->m_1B4.m_next = list[0];
        xl->m_1B4.m_prev = list[n - 2];
        x0->m_1B4.m_prev = list[last];
        x0->m_1B4.m_next = list[1];
        gap = abs(TrackGap(t, &list[last]->m_bike->m_1B4, &list[0]->m_bike->m_1B4));
        best = 0;
        i = last;
        for (j = 0; j < n; j++) {
            int d = abs(TrackGap(t, &list[i]->m_bike->m_1B4, &list[j]->m_bike->m_1B4));

            if (gap < d) {
                gap = d;
                best = j;
            }
            i = j;
        }
        now = gTimerGameTime;
        for (j = 0; j < n; j++) {
            MotoBase *x = list[j]->m_bike;

            int a = x->m_1B4.m_lastPrev;
            int b = x->m_1B4.m_next;

            if (a && a == b && now - list[j]->m_530 > 10000) {
                list[j]->m_530 = now;
                list[j]->m_534 = 0;
            }
            list[j]->m_bike->m_1B4.m_lastPrev = list[j]->m_bike->m_1B4.m_prev;
        }
        return list[best];
    }
    if (n) {
        MotoBase *x = list[0]->m_bike;

        x->m_1B4.m_next = 0;
        x->m_1B4.m_prev = 0;
    }
    return 0;
}

/* Sorts each kind's entries, furthest first, and gives them their places. */
void TrackRankGroups(Track *t) {
    int k;

    for (k = 0; k < t->m_groupCount; k++) {
        int n = t->m_groupSize[k];
        int i;
        int j;

        for (j = n - 1; j > 0; j--) {
            for (i = 0; i < j; i++) {
                MotoAi *a = t->m_groups[k][i];
                MotoAi *b = t->m_groups[k][j];

                if (a->m_1B4.m_place < b->m_1B4.m_place) {
                    t->m_groups[k][i] = b;
                    t->m_groups[k][j] = a;
                }
            }
        }
        for (j = 0; j < n; j++) {
            t->m_groups[k][j]->m_1B4.m_groupRank = j;
        }
    }
}

/* How far b is ahead of a, within half a lap either way. */
int TrackGap(Track *t, RacePos *a, RacePos *b) {
    int d = b->m_dist - a->m_dist;
    int half = t->m_lapLength >> 1;

    while (d > half) {
        d -= t->m_lapLength;
    }
    while (d < -half) {
        d += t->m_lapLength;
    }
    return d;
}

/* A vector not set yet */
static inline void VecUnset(Vector3 *v) {
    v->vx = 0xCDCDCDCD;
    v->vy = 0xCDCDCDCD;
    v->vz = 0xCDCDCDCD;
}

void RacePosInit(RacePos *c) {
    VecUnset(&c->m_n1);
    c->m_d1 = 0xCDCDCDCD;
    c->m_s1 = 0xCDCDCDCD;
    c->m_frac = 0xCDCDCDCD;
    VecUnset(&c->m_n2);
    c->m_d2 = 0xCDCDCDCD;
    c->m_s2 = 0xCDCDCDCD;
    c->m_sec1 = 0xCDCDCDCD;
    c->m_pt1 = 0xCDCDCDCD;
    c->m_sec2 = 0xCDCDCDCD;
    c->m_pt2 = 0xCDCDCDCD;
    c->m_next = 0;
    c->m_prev = 0;
    c->m_lastPrev = 0;
    c->m_ahead = 0;
    c->m_behind = 0;
    c->m_placed = 0;
    c->m_lastDist = 0;
    c->m_dist = 0;
    c->m_58 = 0;
    c->m_lastPrev = 0;
    c->m_lane = 0;
    c->m_ahead = 0;
    c->m_behind = 0;
    c->m_groupRank = 0;
    c->m_place = 0;
}

Frustum *FrustumInit(Frustum *r) {
    int i;

    i = 5;
    while (i--) {
    }
    i = 3;
    while (i--) {
    }
    i = 3;
    while (i--) {
    }
    r->m_24 = r->m_20 = -1;
    r->m_00 = 0;
    r->m_04 = 0;
    r->m_08 = 0;
    r->m_0C = 0;
    r->m_planes = 0;
    r->m_far = 0x64000;
    r->m_1C = 0;
    r->m_lens = 0;
    return r;
}

void FrustumDelete(Frustum *r, int flags) {
    FrustumFree(r);
    if (flags & 1) {
        __builtin_delete(r);
    }
}

/* The frustum set on a camera's lens: its far and near distances and field of view written into it. */
void FrustumSetLens(Frustum *r, CameraLens *s) {
    r->m_lens = s;
    if (s) {
        s->m_34 = r->m_baseHalfFov * 2;
        r->m_lens->m_10 = r->m_halfFov * 2;
        r->m_lens->m_00 = r->m_far > 0x1000 ? r->m_far >> 12 : r->m_far;
        r->m_lens->m_04 = r->m_154 + r->m_eyeHalfWidth > 0x1000
                              ? (r->m_154 + r->m_eyeHalfWidth) >> 12
                              : r->m_154 + r->m_eyeHalfWidth;
    }
}

// x kept within lo and hi, each bound computed only when it's needed
#define CLAMP05(x, lo, hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))

extern "C" {
extern u16 D_800CB088;
extern u16 D_800CB014;
extern int D_800D49A4;
extern s8 D_800C9D74;
extern short gTanTable[]; // tangents by angle
int MulDiv64(int a, int b, int c);
}

static inline void VecSet05(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* A frustum's view set up: its distance a (eased by the screen's size and
 * kept within the frustum's range), its angle b, its frame and the planes'
 * values from them. */
void FrustumSetView(Frustum *r, int a, int b, int c, int d) {
    Vector3 t;
    int u[2]; // never used, but it has its 8 bytes in the frame, as in the original
    int v = a;
    int f;

    if (gRace && !gRace->m_34C) {
        u32 k = D_800CB088;
        int m;

        if (k < D_800CB014) {
            k = D_800CB014;
        }
        if (k == 0x119) {
            k = 0x80;
        } else if (k) {
            int q = 0x10000 / (int)k;

            if (q < 0x40) {
                k = 0x40;
            } else if (q <= 0x200) {
                k = q;
            } else {
                k = 0x200;
            }
        } else {
            k = 0x100;
        }
        v = (a + MulDiv64(a, k, 0x100)) / 2;
        v = CLAMP05(v, ((r->m_158 + r->m_eyeHalfWidth * 3) << 12) + 0x14000,
                    r->m_farMax + r->m_farMax / 2);
        m = r->m_farMax;
        if (gRace->m_304) {
            v = CLAMP05(v, m / 2, m + m / 2);
        } else if (gRace->m_race->m_00 == 0x80) {
            if (!D_800D49A4) {
                v = CLAMP05(v, m / 3, m * 3 / 4);
            } else {
                // The same clamp as below, written another way: the
                // original has two copies of its first half
                int t;

                if (v >= m / 2) {
                    if ((m * 2) >> 1 < v) {
                        t = (m * 2) >> 1;
                    } else {
                        t = v;
                    }
                } else {
                    t = m / 2;
                }
                v = t;
            }
        } else {
            int t;

            if (v < m / 2) {
                t = m / 2;
            } else if ((m * 2) >> 1 < v) {
                t = (m * 2) >> 1;
            } else {
                t = v;
            }
            v = t;
        }
    }
    if (r->m_halfFov == b && v == r->m_far) {
        return;
    }
    r->m_halfFov = b;
    if (r->m_far != v) {
        r->m_far = v;
        if (D_800C4938) {
            CobjetListScaleModels((CobjetList *)D_800C4938, (CobjetPartList *)gModels, v >> 12, c,
                                  d);
        }
    }
    f = r->m_far;
    r->m_154 = f * r->m_baseNear / r->m_farMax - r->m_eyeHalfWidth;
    r->m_apexDist = (r->m_eyeHalfWidth << 13) / gSinCosTable[r->m_halfFov & 0xFFF][0];
    VecSet05(&t, 0, 0, -r->m_apexDist << 12);
    r->m_farHalfWidth = MULSHIFT(r->m_far, (int)gTanTable[b & 0xFFF], 12);
    r->m_midHalfWidth = MULSHIFT(f / 2, (int)gTanTable[b & 0xFFF], 12);
    r->m_14C = MULSHIFT(r->m_158 << 12, (int)gTanTable[b & 0xFFF], 12);
    r->m_170 = (gTanTable[b & 0xFFF] << 8) / gTanTable[r->m_baseHalfFov & 0xFFF] * r->m_farMax / v;
    VecSet05(&r->m_planeNormal0, -gSinCosTable[r->m_halfFov & 0xFFF][1] << 14, 0,
             -gSinCosTable[r->m_halfFov & 0xFFF][0] << 14);
    VecSet05(&r->m_planeNormal1, 0, 0, -0x4000000);
    VecSet05(&r->m_planeNormal2, gSinCosTable[r->m_halfFov & 0xFFF][1] << 14, 0,
             -gSinCosTable[r->m_halfFov & 0xFFF][0] << 14);
    if (r->m_lens) {
        if (!gRace || !D_800C9D74) {
            r->m_lens->m_44 = 0x1000;
        } else {
            r->m_lens->m_44 = 0x1555;
        }
        FrustumSetLens(r, r->m_lens);
    }
}

/* The old chunk_06's head, from FrustumSetup to FrustumStaticInit, the file's static
 * initializer (its tail is the particles' file, chunk_07). (docs/matching/issue-7-langimg-
 * chunk06.md) */

extern "C" {
// A span of a triangle for FrustumScanSpan: its height and first row, which
// half, and the frustum's values it needs
struct Span06 {
    int m_h;
    int m_04[4];
    int m_z;
    int m_up;
    int m_nx;
    int m_nz;
    int m_d;
    int m_k;
    int m_138;
    int m_cx;
    int m_cz;
    int m_158;
    int m_154;
    int m_15C;
    int m_count;
};

extern int gGameTrack;
void FrustumScanSpan(Frustum *r, int *xa, int sa, int *xb, int sb, struct Span06 *s);
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
}

static inline void VecSet(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* A frustum set up: its ranges and arrays, three planes on its own normals,
 * its frame from the angle m_150. */
void FrustumSetup(Frustum *r, int n0, int n1, int a, int b, int c, int d, int e, int f, int g,
                  int h) {
    Plane *p, *q;
    int i, j;

    r->m_farMax = a << 12;
    r->m_eyeHalfWidth = e;
    r->m_158 = c;
    r->m_17C = c;
    r->m_154 = b - e;
    r->m_baseNear = b;
    r->m_baseHalfFov = (d << 12) / 360;
    FrustumSetView(r, a << 12, r->m_baseHalfFov, 0x800, 0);
    r->m_baseFarHalfWidth = r->m_farHalfWidth;
    FrustumFree(r);
    r->m_08 = n0;
    r->m_0C = n1;
    if (n0) {
        r->m_00 = new int[n0];
    }
    if (r->m_0C) {
        r->m_04 = new int[r->m_0C];
    }
    r->m_1C = f;
    r->m_20 = g;
    r->m_24 = h;
    FrustumClearCells(r);
    q = p = new Plane[3];
    i = 2;
    do {
        PlaneInit(q);
        q++;
    } while (--i != -1);
    r->m_planes = p;
    for (j = 0; j < 3; j++) {
        r->m_planes[j].m_n = &r->m_normals[j];
    }
    VecSet(&r->m_planeNormal0, -gSinCosTable[r->m_halfFov & 0xFFF][1] << 14, 0,
           -gSinCosTable[r->m_halfFov & 0xFFF][0] << 14);
    VecSet(&r->m_planeNormal1, 0, 0, -0x4000000);
    VecSet(&r->m_planeNormal2, gSinCosTable[r->m_halfFov & 0xFFF][1] << 14, 0,
           -gSinCosTable[r->m_halfFov & 0xFFF][0] << 14);
    VecSet(&r->m_planePoint0, 0, 0, 0);
    VecSet(&r->m_planePoint1, 0, 0, 0);
    VecSet(&r->m_planePoint2, 0, 0, 0);
}

/* The frustum's arrays freed. */
void FrustumFree(Frustum *r) {
    if (r->m_00) {
        delete[] r->m_00;
        r->m_00 = 0;
    }
    if (r->m_04) {
        delete[] r->m_04;
        r->m_04 = 0;
    }
    if (r->m_planes) {
        delete[] r->m_planes;
        r->m_planes = 0;
    }
}

void FrustumClearCells(Frustum *r) {
    if (r->m_08) {
        memset(r->m_00, 0, r->m_08 * 4);
    }
}

/* The frustum placed by a matrix: its side axes from its slot's angle, its
 * planes' normals and distances, and its outline's ten points, each
 * rotated, then moved by the translation. */
void FrustumTransform(Frustum *r, MATRIX *m) {
    Vector3 p;
    Vector3 a, b, c, d, e, f, g, h, t, k;
    volatile int u; // never used: its 4 bytes come before the spill slot, as in the original
    Plane *pl;
    int i;
    int w, s, x;

    if (r->m_lens) {
        int j = (r->m_lens->m_38 / 2) & 0xFFF;

        VecSet(&r->m_58, 0, -gSinCosTable[j][1] << 14, -gSinCosTable[j][0] << 14);
        VecSet(&r->m_64, 0, gSinCosTable[j][1] << 14, -gSinCosTable[j][0] << 14);
    }
    GTE_SET_RT_V(m);
    pl = r->m_planes;
    for (i = 0; i < 3; i++, pl++) {
        Vector3 *pp = &p;

        VecRotateGte((Vector3 *)(&r->m_planeNormal0 + i), pl->m_n);
        VecRotateGte((Vector3 *)(&r->m_planePoint0 + i), pp);
        VecAdd(pp, (Vector3 *)m->t);
        pl->m_d = -(MULSHIFT(pl->m_n->vx, p.vx, 26) + MULSHIFT(pl->m_n->vy, p.vy, 26) +
                    MULSHIFT(pl->m_n->vz, p.vz, 26));
    }
    r->m_apexDist = (r->m_eyeHalfWidth << 13) / gSinCosTable[r->m_halfFov & 0xFFF][0];
    VecSet(&t, 0, 0, -r->m_apexDist << 12);
    w = s = r->m_eyeHalfWidth * 4096;
    if (gRace && !(gRace->m_race->m_00 & 0xA8) && gGameTrack != 0x10 && gGameTrack != 8) {
        w = s + (s >> 1);
    }
    c.vy = d.vy = b.vy = a.vy = 0;
    e.vx = -s;
    f.vx = s;
    e.vy = f.vy = 0;
    e.vz = f.vz = -w;
    k.vx = k.vy = 0;
    k.vz = s;
    b.vx = r->m_midHalfWidth + s;
    a.vx = -b.vx;
    b.vz = a.vz = r->m_far / 2;
    c.vx = -r->m_midHalfWidth / 2 - s;
    d.vx = -c.vx;
    c.vz = d.vz = r->m_far;
    h.vx = r->m_14C + s / 4 * 5;
    g.vx = -h.vx;
    h.vy = g.vy = 0;
    h.vz = g.vz = r->m_158 * 3 << 10;
    VecRotateGte(&t, &r->m_apex);
    VecAdd(&r->m_apex, (Vector3 *)m->t);
    VecRotateGte(&a, &r->m_outline[0]);
    VecAdd(&r->m_outline[0], (Vector3 *)m->t);
    VecRotateGte(&b, &r->m_outline[1]);
    VecAdd(&r->m_outline[1], (Vector3 *)m->t);
    VecRotateGte(&c, &r->m_outline[2]);
    VecAdd(&r->m_outline[2], (Vector3 *)m->t);
    VecRotateGte(&d, &r->m_outline[3]);
    VecAdd(&r->m_outline[3], (Vector3 *)m->t);
    VecRotateGte(&e, &r->m_outline[4]);
    VecAdd(&r->m_outline[4], (Vector3 *)m->t);
    VecRotateGte(&f, &r->m_outline[5]);
    VecAdd(&r->m_outline[5], (Vector3 *)m->t);
    VecRotateGte(&k, &r->m_outline[6]);
    VecAdd(&r->m_outline[6], (Vector3 *)m->t);
    VecRotateGte(&g, &r->m_outline[7]);
    VecAdd(&r->m_outline[7], (Vector3 *)m->t);
    VecRotateGte(&h, &r->m_outline[8]);
    VecAdd(&r->m_outline[8], (Vector3 *)m->t);
}

/* Whether v is inside the frustum's three planes; its depth past the
 * second. */
int FrustumContains(Frustum *r, Vector3 *v, int lo, int hi, int *depth) {
    int ok = 1;
    int i;

    for (i = 0; i < 3; i++) {
        int d = PlaneDist(&r->m_planes[i], v);

        if (lo < d) {
            ok = 0;
            break;
        }
        if (i == 1) {
            *depth = -d;
            if (hi < -d) {
                ok = 0;
                break;
            }
        }
    }
    return ok;
}

/* The frustum's distance (or its own), and its planes' normals as the
 * light matrix. */
void FrustumCullBegin(Frustum *r, int dist) {
    MATRIX m;

    r->m_culling = 1;
    r->m_cullDist = dist ? dist >> 8 : r->m_far >> 8;
    m.m[0][0] = r->m_planes[0].m_n->vx >> 14;
    m.m[0][1] = r->m_planes[0].m_n->vy >> 14;
    m.m[0][2] = r->m_planes[0].m_n->vz >> 14;
    m.m[1][0] = r->m_planes[1].m_n->vx >> 14;
    m.m[1][1] = r->m_planes[1].m_n->vy >> 14;
    m.m[1][2] = r->m_planes[1].m_n->vz >> 14;
    m.m[2][0] = r->m_planes[2].m_n->vx >> 14;
    m.m[2][1] = r->m_planes[2].m_n->vy >> 14;
    m.m[2][2] = r->m_planes[2].m_n->vz >> 14;
    GTE_SET_LIGHT_M(&m);
}

void FrustumCullEnd(Frustum *r) {
    r->m_culling = 0;
}

/* Whether a sphere is in front of the camera, in the light matrix's
 * frame. */
int FrustumSphereVisible(Frustum *r, Vector3 *p, int radius) {
    int x = p->vx;
    int y = p->vy;
    int z = p->vz;
    int ok;

    x -= gCamera->m_pos.vx;
    y -= gCamera->m_pos.vy;
    z -= gCamera->m_pos.vz;
    x >>= 8;
    y >>= 8;
    z >>= 8;
    GTE_SET_IR(x, y, z);
    GTE_MVMVA_LIR();
    GTE_GET_MAC(x, y, z);
    radius >>= 8;
    ok = x < radius && y < radius && z < radius;
    if (r->m_cullDist >= 0) {
        int v = 0;

        if (ok) {
            v = -y < r->m_cullDist + radius;
        }
        ok = v;
    }
    return ok;
}

/* FrustumSphereVisible for n spheres, stride bytes apart. */
void FrustumSpheresVisible(Frustum *r, Sphere *s, int n, u8 *out, int stride) {
    for (; n; n--) {
        *out++ = FrustumSphereVisible(r, &s->m_pos, s->m_radius);
        s = (Sphere *)((u8 *)s + stride);
    }
}

/* The frustum's outline as six triangles on the ground, scaled down by
 * m_164, handed to FrustumScanTriangles with the other arguments. */
void FrustumScanGround(Frustum *r, int a, int b, int c, int *d, int *e, int *f) {
    Vector3 t[6][3];
    int i = 18;

    while (i--) {
    }
    t[0][0].vx = r->m_outline[4].vx / r->m_eyeHalfWidth;
    t[0][0].vz = r->m_outline[4].vz / r->m_eyeHalfWidth;
    t[0][1].vx = r->m_outline[8].vx / r->m_eyeHalfWidth;
    t[0][1].vz = r->m_outline[8].vz / r->m_eyeHalfWidth;
    t[0][2].vx = r->m_outline[5].vx / r->m_eyeHalfWidth;
    t[0][2].vz = r->m_outline[5].vz / r->m_eyeHalfWidth;
    t[1][0].vx = r->m_outline[4].vx / r->m_eyeHalfWidth;
    t[1][0].vz = r->m_outline[4].vz / r->m_eyeHalfWidth;
    t[1][1].vx = r->m_outline[7].vx / r->m_eyeHalfWidth;
    t[1][1].vz = r->m_outline[7].vz / r->m_eyeHalfWidth;
    t[1][2].vx = r->m_outline[8].vx / r->m_eyeHalfWidth;
    t[1][2].vz = r->m_outline[8].vz / r->m_eyeHalfWidth;
    t[2][0].vx = r->m_outline[1].vx / r->m_eyeHalfWidth;
    t[2][0].vz = r->m_outline[1].vz / r->m_eyeHalfWidth;
    t[2][1].vx = r->m_outline[8].vx / r->m_eyeHalfWidth;
    t[2][1].vz = r->m_outline[8].vz / r->m_eyeHalfWidth;
    t[2][2].vx = r->m_outline[7].vx / r->m_eyeHalfWidth;
    t[2][2].vz = r->m_outline[7].vz / r->m_eyeHalfWidth;
    t[3][0].vx = r->m_outline[1].vx / r->m_eyeHalfWidth;
    t[3][0].vz = r->m_outline[1].vz / r->m_eyeHalfWidth;
    t[3][1].vx = r->m_outline[7].vx / r->m_eyeHalfWidth;
    t[3][1].vz = r->m_outline[7].vz / r->m_eyeHalfWidth;
    t[3][2].vx = r->m_outline[0].vx / r->m_eyeHalfWidth;
    t[3][2].vz = r->m_outline[0].vz / r->m_eyeHalfWidth;
    t[4][0].vx = r->m_outline[1].vx / r->m_eyeHalfWidth;
    t[4][0].vz = r->m_outline[1].vz / r->m_eyeHalfWidth;
    t[4][1].vx = r->m_outline[0].vx / r->m_eyeHalfWidth;
    t[4][1].vz = r->m_outline[0].vz / r->m_eyeHalfWidth;
    t[4][2].vx = r->m_outline[2].vx / r->m_eyeHalfWidth;
    t[4][2].vz = r->m_outline[2].vz / r->m_eyeHalfWidth;
    t[5][0].vx = r->m_outline[1].vx / r->m_eyeHalfWidth;
    t[5][0].vz = r->m_outline[1].vz / r->m_eyeHalfWidth;
    t[5][1].vx = r->m_outline[2].vx / r->m_eyeHalfWidth;
    t[5][1].vz = r->m_outline[2].vz / r->m_eyeHalfWidth;
    t[5][2].vx = r->m_outline[3].vx / r->m_eyeHalfWidth;
    t[5][2].vz = r->m_outline[3].vz / r->m_eyeHalfWidth;
    FrustumScanTriangles(r, a, b, c, d, e, f, &t[0][0], 6);
}

/* zmax declared before the vertices, the cut's z0 - zmax in its own local
 * and the do-while (a macro's, likely) came from the permuter and sweeps;
 * the far half's cut is its own local (d) too
 * (docs/matching/issue-7-langimg-chunk06.md). */
/* The frustum's ground triangles walked: each one's vertices turned so the
 * first is the farthest (z), cut at the frustum's last row, its two halves
 * handed to FrustumScanSpan with their edges' slopes (16.12, x per z); what
 * that adds to the frustum's counts at 0x28 to 0x30 is added (in quarters)
 * to *pa, *pb and *pc, and their sum returned. */
int FrustumScanTriangles(Frustum *r, int a, int b, int c, int *pa, int *pb, int *pc, Vector3 *tris,
                         int n) {
    Span06 s;
    int xa, xb;
    int zmax;
    int x0, z0, x1, z1, x2, z2;
    int sa, sb;
    int h, z;
    int c0, c1, c2;
    int ret;

    r->m_28 = a;
    r->m_2C = b;
    r->m_30 = c;
    zmax = (r->m_24 - 1) << 12;
    *pa = 0;
    *pb = 0;
    *pc = 0;
    s.m_nx = r->m_planes[1].m_n->vx >> 14;
    s.m_nz = r->m_planes[1].m_n->vz >> 14;
    s.m_d = r->m_planes[1].m_d;
    s.m_k = r->m_eyeHalfWidth * s.m_nx;
    s.m_138 = r->m_apexDist;
    s.m_cx = r->m_apex.vx;
    s.m_cz = r->m_apex.vz;
    s.m_158 = r->m_158;
    s.m_154 = r->m_154;
    s.m_15C = r->m_far >> 12;
    s.m_count = 2;
    do {
        x0 = tris->vx;
        z0 = tris->vz;
        tris++;
        x1 = tris->vx;
        z1 = tris->vz;
        tris++;
        x2 = tris->vx;
        z2 = tris->vz;
        tris++;
        c0 = r->m_28;
        c1 = r->m_2C;
        c2 = r->m_30;
        while (z0 < z1 || z0 < z2) {
            int tx = x0;
            int tz = z0;

            x0 = x1;
            x1 = x2;
            x2 = tx;
            z0 = z1;
            z1 = z2;
            z2 = tz;
        }
        // one more reference to z2, so that z0 (its priority otherwise the
        // higher by a hair) takes the original's $s3 and z2 $s2
        __asm__("" : : "r"(z2));
        if (z1 >= z2) {
            if (z2 < z0 && zmax >= z2) {
                sa = ((x2 - x0) << 6) / (z2 - z0) << 6;
                xa = x0;
                h = z1 - z0;
                if (h < 0 && zmax >= z1) {
                    if (h >= -0xFFF) {
                        sb = 0;
                    } else {
                        sb = ((x1 - x0) << 6) / h << 6;
                    }
                    z = z0;
                    xb = x0;
                    if (zmax < z) {
                        z = zmax - z;
                        if (h < -0x1000) {
                            xa += MULSHIFT(sa, z, 12);
                            xb += MULSHIFT(sb, z, 12);
                        }
                        h -= z;
                        z = zmax;
                    }
                    if (z1 < 0) {
                        h -= z1;
                    }
                    s.m_h = h;
                    s.m_z = z;
                    s.m_up = 1;
                    FrustumScanSpan(r, &xa, sa, &xb, sb, &s);
                }
                h = z2 - z1;
                if (h < 0) {
                    if (h >= -0xFFF) {
                        sb = 0;
                    } else {
                        sb = ((x2 - x1) << 6) / h << 6;
                    }
                    z = z1;
                    xb = x1;
                    if (zmax < z) {
                        z = zmax - z;
                        do {
                            int d0 = zmax - z0;

                            if (h < -0x1000) {
                                xa = x0 + MULSHIFT(sa, d0, 12);
                            }
                        } while (0);
                        xb = x1 + MULSHIFT(sb, z, 12);
                        h -= z;
                        z = zmax;
                    }
                    if (z2 < 0) {
                        h -= z2;
                    }
                    s.m_h = h;
                    s.m_z = z;
                    s.m_up = 0;
                    FrustumScanSpan(r, &xa, sa, &xb, sb, &s);
                }
            }
        } else if (z1 < z0 && zmax >= z1) {
            sb = ((x1 - x0) << 6) / (z1 - z0) << 6;
            h = z2 - z0;
            xb = x0;
            if (h < 0 && zmax >= z2) {
                if (h >= -0x7FF) {
                    sa = 0;
                } else {
                    sa = ((x2 - x0) << 6) / h << 6;
                }
                z = z0;
                xa = x0;
                if (zmax < z) {
                    int d = zmax - z;

                    if (h < -0x800) {
                        xa += MULSHIFT(sa, d, 12);
                        xb += MULSHIFT(sb, d, 12);
                    }
                    h -= d;
                    z = zmax;
                }
                if (z2 < 0) {
                    h -= z2;
                }
                s.m_h = h;
                s.m_z = z;
                s.m_up = 1;
                FrustumScanSpan(r, &xa, sa, &xb, sb, &s);
            }
            h = z1 - z2;
            if (h < 0) {
                if (h >= -0x7FF) {
                    sa = 0;
                } else {
                    sa = ((x1 - x2) << 6) / h << 6;
                }
                z = z2;
                xa = x2;
                if (zmax < z) {
                    int d0 = z0 - zmax;

                    z -= zmax;
                    if (h < -0x800) {
                        xa = x2 - MULSHIFT(sa, z, 12);
                        xb = x0 - MULSHIFT(sb, d0, 12);
                    }
                    h -= z;
                    z = zmax;
                }
                if (z1 < 0) {
                    h -= z1;
                }
                s.m_h = h;
                s.m_z = z;
                s.m_up = 0;
                FrustumScanSpan(r, &xa, sa, &xb, sb, &s);
            }
        }
        *pa += (r->m_28 - c0) >> 2;
        *pb += (r->m_2C - c1) >> 2;
        *pc += (r->m_30 - c2) >> 2;
        ret = *pa + *pb + *pc;
        if (s.m_count) {
            s.m_count--;
        }
    } while (--n);
    return ret;
}

/* The walk is written with gotos in the original's block order; the
 * walk's cell index is its own int after the cursor (so r->m_30, the
 * second half-slope and the width take 0x34 to 0x3C). */
/* A triangle half's rows walked (FrustumScanTriangles): each row's span of
 * columns, xa to xb widened by half a slope each way and clipped to the
 * frustum's width, looked up in the row's run-length table (runs of cells,
 * gaps negative), and each cell in it not flagged yet (0x8000 at 8)
 * flagged and listed at r->m_28 (s->m_count set) or r->m_2C. xa and xb are
 * stepped by their slopes a row at a time, the last step a fraction when
 * the half ends mid-row (s->m_up). */
// A ground cell (12 bytes): its position, and a flag (0x8000) once listed
struct Cell06 {
    short m_x;
    short m_z;
    u8 m_04[4];
    short m_flags;
    short m_0A;
};

// A row of cells: its runs (filled when positive, empty when negative),
// how many, and its first cell's index
struct Row06 {
    u8 m_00;
    u8 m_n;
    u8 m_02[4];
    u16 m_base;
    s8 *m_runs;
};

// Where a walk of a row's runs is
struct Cursor06 {
    u8 m_00;
    u8 m_n;
    u8 m_i;
    u8 m_left;
    u8 m_04;
    s8 m_run;
    u16 m_base;
    s8 *m_runs;
    s8 *m_p;
};

void FrustumScanSpan(Frustum *r, int *pxa, int sa, int *pxb, int sb, Span06 *s) {
    u8 buf[0x20];
    Cursor06 c;
    int idx;
    int xa, xb;
    int ha, hb;
    int w;
    Cell06 **la, **lb;
    int m30;
    Cell06 *cells;

    ha = sa / 2;
    xa = *pxa;
    xb = *pxb;
    la = (Cell06 **)r->m_28;
    lb = (Cell06 **)r->m_2C;
    w = r->m_20 << 12;
    cells = *(Cell06 **)(*(u8 **)((u8 *)gRace + 0xC70) + 0x24);
    c.m_runs = (s8 *)buf;
    m30 = r->m_30;
    if (ha <= -0x2000 || ha >= 0x2000) {
        ha = 0;
    }
    hb = sb / 2;
    if (hb <= -0x2000 || hb >= 0x2000) {
        hb = 0;
    }
    if (s->m_h < 0) {
        do {
            if (s->m_z / 4096 >= 0) {
                int x0 = xa;
                int x1;

                if (ha != 0) {
                    // Each t pinned to the original's $a1: as pseudos they outrank s->m_z
                    // (loaded for the test above, kept for the row) for $v1
                    register int t asm("$5") = xa - ha;

                    if (t < xa) {
                        x0 = t;
                    }
                }
                if (x0 < w) {
                    if (x0 < 0) {
                        x0 = 0;
                    }
                    x1 = xb;
                    if (hb != 0) {
                        register int t asm("$5") = xb - hb;

                        if (xb < t) {
                            x1 = t;
                        }
                    }
                    x1 += 0x1000;
                    if (x1 >= 0) {
                        Row06 **rp;
                        int n;
                        Cell06 *cell;

                        if (x1 >= w) {
                            x1 = w;
                        }
                        // The row first, as the original, and in rp itself: a pseudo of
                        // its own outranks the columns' quotients' temporaries (and takes
                        // $v0); in rp it gets the original's $a1 after them, and the index
                        // is added first (addu $a1, $v0, $v1)
                        rp = (Row06 **)(s->m_z / 4096);
                        x0 /= 4096;
                        x1 /= 4096;
                        rp = (Row06 **)((int)rp * 4 + r->m_1C);
                        n = x1 - x0;
                        if (*rp != 0) {
                            // skip set first (sched keeps the copy above the constants, as
                            // the original), seen before left (their order there too)
                            int skip = x0;
                            int filled = 0;
                            int off = -0x100;
                            int seen = 0;
                            int left = 0;
                            int i = 1;
                            int nr;
                            int *pidx = &idx;
                            s8 *p;
                            // run pinned to $a1: skip inherits x0's preference for $a1 (x0 is
                            // copied from the pinned t), and global alloc keeps it from run,
                            // which then takes $a2 (the original's p) and rotates the walk's
                            // registers
                            register int run asm("$5");
                            int start;
                            int k;
                            u8 nx;

                            start = skip;
                            c.m_n = (*rp)->m_n;
                            c.m_base = (*rp)->m_base;
                            c.m_runs = (*rp)->m_runs;
                            idx = 0;
                            p = c.m_runs;
                            nr = c.m_n;
                            do {
                                run = *p++;
                            } while (0);
                            if (run >= 0) {
                                goto pos;
                            }
                            run = -run;
                            if (skip >= run) {
                                goto consume;
                            }
                            if (i == nr) {
                                goto done;
                            }
                        gap:
                            *pidx = c.m_base + filled;
                            off = start - seen - run;
                            left = *p - 1;
                            goto done;
                        pos:
                            if (skip < run) {
                                goto hit;
                            }
                            filled += run;
                        consume:
                            skip -= run;
                            seen += run;
                            if (i >= nr) {
                                goto done;
                            }
                            run = *p++;
                            i++;
                            if (run >= 0) {
                                goto pos;
                            }
                            run = -run;
                            if (skip >= run) {
                                goto consume;
                            }
                            if (i != nr) {
                                goto gap;
                            }
                        done:
                            nx = *(u8 *)p;
                            k = off;
                            c.m_p = p;
                            c.m_i = i;
                            c.m_left = left;
                            c.m_run = nx;
                            if (k >= 0) {
                                cell = &cells[idx];
                                goto sel;
                            }
                            goto chk;
                        hit:
                            p--;
                            i--;
                            {
                                // $v1 for the difference: with run a hard register dying
                                // here, local alloc would put it in $a1
                                register int d asm("$3") = run - skip;

                                off = d - 1;
                            }
                            left = off;
                            *pidx = c.m_base + filled + skip;
                            goto done;
                        chk:
                            if (idx != -1) {
                                cell = &cells[idx];
                            } else {
                                cell = 0;
                            }
                        sel:
                            if (k >= 0) {
                                if (n < -off) {
                                    n = 0;
                                }
                                goto ok;
                            } else {
                                k = -off;
                                if (n >= k) {
                                    n -= k;
                                    goto ok;
                                }
                            }
                        }
                        n = 0;
                    ok:
                        if (n > 0) {
                            int skip2;
                            s8 run;
                            u8 i, nr, left;
                            s8 *p;
                            int cnt;

                            {
                                int x = cell->m_x << 12;
                                int nx = s->m_nx;
                                int v = *(int *)cell;
                                int nz = s->m_nz;

                                MULSHIFT(x, nz, 12);
                                MULSHIFT((v >> 16) << 12, nx, 12);
                            }
                            skip2 = -1;
                            run = c.m_run;
                            i = c.m_i;
                            nr = c.m_n;
                            left = c.m_left;
                            p = c.m_p;
                            cnt = s->m_count;
                            while (n > 0) {
                                short f = cell->m_flags;
                                int k;

                                if (!(f & 0x8000)) {
                                    if (cnt) {
                                        *la++ = cell;
                                    } else {
                                        *lb++ = cell;
                                    }
                                    cell->m_flags = f | 0x8000;
                                }
                                if (skip2 <= 0) {
                                    if (left != 0 && run > 0) {
                                        k = left = left - 1;
                                    } else {
                                        k = 0;
                                        if (left == 0) {
                                            i++;
                                            p++;
                                            if (i >= nr) {
                                                k = -128;
                                            }
                                        }
                                        if (k == 0) {
                                            run = *p;
                                            if (run < 0) {
                                                k = run;
                                                if (i + 1 < nr) {
                                                    p++;
                                                    run = *p;
                                                    i++;
                                                    left = run - 1;
                                                } else {
                                                    left = 0xFF;
                                                }
                                            } else {
                                                k = left = left - 1;
                                            }
                                        }
                                    }
                                    skip2 = k - 1;
                                } else {
                                    k = skip2;
                                    skip2--;
                                    left--;
                                }
                                if (k < 0) {
                                    n += k;
                                    if (n <= 0) {
                                        break;
                                    }
                                    cell++;
                                    skip2 = -1;
                                } else {
                                    cell++;
                                    n--;
                                }
                            }
                        }
                    }
                }
            }
            xa -= sa;
            xb -= sb;
            s->m_z -= 0x1000;
            s->m_h += 0x1000;
        } while (s->m_h < 0);
        if (s->m_up) {
            int k = 0x1000 - s->m_h;

            xa += sa - MULSHIFT(sa, k, 12);
            xb += sb - MULSHIFT(sb, k, 12);
        }
    }
    r->m_28 = (int)la;
    r->m_2C = (int)lb;
    r->m_30 = m30;
    *pxa = xa;
    *pxb = xb;
    c.m_runs = 0;
}

/* The static frustum's last user gone: destroyed. */
void FrustumStaticFini(void) {
    if (--gFrustumRefs == 0) {
        FrustumDelete((Frustum *)&gFrustumSmall, 2);
    }
}

/* The static frustum's first user: set up. */
void FrustumStaticInit(void) {
    if (++gFrustumRefs == 1) {
        FrustumInit((Frustum *)&gFrustumSmall);
    }
}

/* The end of the frustum's file: its uninitialized globals (docs/data_map.md,
 * ".bss"; gFrustum aligned to 8 after the users count, as ASPSX did), and the
 * names other chunks read four of gFrustum's words by. */
int gFrustumRefs;
Frustum gFrustum;
__asm__(".globl gFrustumFar, D_800CA940, D_800CA948, D_800CA94C");
SECOND_NAME("gFrustumFar", "gFrustum + 0x15C");
SECOND_NAME("D_800CA940", "gFrustum + 0x168");
SECOND_NAME("D_800CA948", "gFrustum + 0x170");
SECOND_NAME("D_800CA94C", "gFrustum + 0x174");

#include "common.h"
#include "langimg/font.h"
#include "gte.h"
#include "mulshift.h"
#include "match.h"
#include "langimg/motor.h"
#include "langimg/display.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/bike.h"
#include "langimg/hud.h"
#include "langimg/rumble.h"
#include "langimg/vtable.h"
#include "langimg/cobjet.h"

/* The game's code built with GCC 2.91.66: the HUD, its items, texts, sprites and feed. One
 * original file (docs/source_files.md): the old chunk_44c and chunk_45 up to HudStaticInit, its
 * static initializer, and the items' IsUsed after it (inlines only the vtables name, written at
 * the end of the file). Its data is the items' vtables, its .sbss gHud to gHudUsers.
 * (docs/matching/issue-45-langimg-chunk44.md) */

extern "C" {
void __builtin_delete(void *p);
void __builtin_vec_delete(void *p);

// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_44(int a, short *v);
void func_800B031C(int a, int b);
void *__builtin_vec_new(unsigned int n);
void *memset(void *p, int c, unsigned int n);

extern u8 D_800C885C, D_800C885D;
extern int D_800C8860;
extern int D_800CC030[];
int func_80077BE4(int a, int b, int c, int d);

void func_80079AE4(void *m, int scale);
struct Shk44 {
    u8 m_00[0xC2];
    s8 m_C2; // a strong shake
    s8 m_C3; // a long one
};
// A player's racer as the pad's vibration reads it
struct Ply44 {
    u8 m_00[0x30];
    CobjetMotoHumain *m_30;
    u8 m_34[0x155];
    s8 m_189; // racing
    u8 m_18A[0x6];
    Shk44 m_190;
};
int MotoOffRoad(CobjetMotoHumain *b);
// ui.h's ADD_PRIM_E: links packet p in at ordering table entry ot (lwl/swl on the links' 3
// bytes), as a statement expression (HudFeedDraw's link registers need it)
#define ADD_PRIM44_E(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })
}

extern "C" {
// A short vector (SVECTOR)
struct SVec44 {
    short x, y, z, pad;
};
// What a bike's owner turns (its m_330)
struct Turn44 {
    u8 m_00[0x94];
    SVec44 m_94;
};
// A bike's owner: its kind in bits 1-5 of the first word
struct BOwn44 {
    int m_00;
    u8 m_04[0x32C];
    Turn44 *m_330;
};
struct BLnk44;
// The bike as the lean pass reads it
struct Bk44 {
    u8 m_00[0x54];
    BOwn44 *m_54;
    u8 m_58[0x7C];
    int m_D4; // the lean, with its rate at 0xD8
    int m_D8;
    u8 m_DC[0x71];
    s8 m_14D; // set: skipped
    u8 m_14E[0xA];
    s8 m_158; // on the ground
    u8 m_159[0x5B];
    BLnk44 *m_1B4;
    u8 m_1B8[0xC0];
    int m_278; // its speed
    u8 m_27C[0x24];
    int m_2A0;
    u8 m_2A4[0x44];
    int m_2E8;
    u8 m_2EC[8];
    int m_2F4;
    u8 m_2F8[0x60];
    int m_358;
    u8 m_35C[0x94];
    int m_3F0; // its state
    int m_3F4, m_3F8;
    u8 m_3FC[0x24];
    int m_420;
    u8 m_424[0x10];
    int m_434;
    u8 m_438[0x1C];
    int m_454;
};
// The next bike in the ring
struct BLnk44 {
    u8 m_00[0x30];
    Bk44 *m_30;
};
int func_80063428(Bk44 *b);
void func_80063434(Bk44 *b, int v);
int func_8006343C(Bk44 *b);
void func_80063448(Bk44 *b, int v);
void func_800692EC(Bk44 *b);
}

// The getter's call through Get44 sets its argument before the sum and the halving, as the
// original; called directly, the move comes out last before the jal.
HudItem *HudItemInit(HudItem *o) {
    o->m_vt = gHudItemVtable;
    HudItemReset(o);
    return o;
}

void HudItemReset(HudItem *o) {
    o->m_kind = 1;
    o->m_colour = 0xFFFF;
    o->m_align = 0;
    o->m_40 = 8;
    o->m_42 = 0;
    o->m_mask = -1;
    o->m_moveStart = 0;
    o->m_moveEnd = 0;
}

/* The item's place on the screen: its own in pixels, or a fraction of the screen's inner size,
 * from its inner corner. */
void HudItemPlace(HudItem *o, Screen *x) {
    int a = o->m_x;
    int b = o->m_y;
    int sa = x->m_innerW;
    int sb = x->m_innerH;
    int ob = x->m_top;
    int oa = x->m_left;

    if ((u32)(a + 0x1FF) >= 0x3FF) {
        a = ((a >> 12) * sa) >> 12;
    }
    {
        int c; // the second in a variable of its own (scaled in place, b's copy is missing)

        if ((u32)(b + 0x1FF) >= 0x3FF) {
            c = ((b >> 12) * sb) >> 12;
        } else {
            c = b;
        }

        a += oa;
        c += ob;
        o->m_sx = a;
        o->m_sy = c;
    }
}

/* A move from the position to (x, y) set up over d frames from frame t: both ends shifted left
 * as far as the larger distance's leading zeros allow (GTE_LZC). One variable for both
 * distances (a global pseudo: x's distance and the 30 then share $v0) and a count of each
 * branch's own (local to its block, $v1). */
void HudItemMoveTo(HudItem *o, int x, int y, int t, short d) {
    int sx = 0;
    int sy = 0;
    int ox = o->m_x;
    int oy = o->m_y;
    int dd;
    int s;

    o->m_moveStart = gTimerRunTime + t;
    o->m_moveEnd = o->m_moveStart + d;
    if (x != ox) {
        int lz;

        dd = x - ox;
        GTE_LZC(lz, dd);
        sx = 30 - lz;
    }
    dd = y - oy;
    if (y != oy) {
        int lz;

        GTE_LZC(lz, dd);
        sy = 30 - lz;
    }
    s = sy;
    if (s < sx) {
        s = sx;
    }
    o->m_fromX = ox << s;
    o->m_fromY = oy << s;
    o->m_toX = x << s;
    o->m_toY = y << s;
    o->m_moveShift = s;
}

void HudItemAdded(void) {
}

/* The move set up by HudItemMoveTo at frame now: the position between its ends, or the end
 * once it's past (the move then over). */
void HudItemUpdate(HudItem *o, int now) {
    int last = o->m_moveEnd;
    int first = o->m_moveStart;
    int s = o->m_moveShift;
    int x0 = o->m_fromX;
    int x1 = o->m_toX;
    int y0 = o->m_fromY;
    int y1 = o->m_toY;
    int f;

    if (first < last && now >= first) {
        if (last < now) {
            o->m_x = x1 >> s;
            o->m_y = y1 >> s;
            o->m_moveStart = 0;
            o->m_moveEnd = 0;
            return;
        }
        f = ((now - first) << 16) / (last - first);
        o->m_x = (x0 >> s) + MULSHIFT(x1 - x0, f, s + 16);
        o->m_y = (y0 >> s) + MULSHIFT(y1 - y0, f, s + 16);
    }
}

// A virtual function: its argument passed on to the vtable's entry 7 untouched
int HudItemDraw(HudItem *o, int a) {
    if (o->m_mask & gModuleAdding->m_04) {
        o->m_colour &= 0xFFFFFF;
        ((void (*)(void *, int))o->m_vt[7].m_func)((char *)o + o->m_vt[7].m_delta, a);
        return 1;
    }
    return 0;
}

void HudItemRelease(HudItem *o) {
    HUD_VCALLV(o, 1);
}

HudText *HudTextInit(HudText *o) {
    HudItemInit(o);
    o->m_vt = gHudTextVtable;
    HudTextReset(o);
    return o;
}

void HudTextReset(HudText *o) {
    HudItemReset(o);
    o->m_kind = 1;
    o->m_font = 0x12;
    o->m_text = 0;
    o->m_slot = -1;
}

/* A text drawn: its colour and its mode set when they changed, then its text with the
 * font picked by the value at 0x4A; 0 without a font. */
int HudTextDrawAt(HudText *o, int a, short *h) {
    int r = 0;
    int font = D_800CC030[o->m_font];

    if (font) {
        r = 1;
        if (HudItemDraw(o, a)) {
            gFontFlags = o->m_align;
            if (o->m_colour != gFontColour) {
                gFontColour = o->m_colour;
                FontSetColour();
            }
            if (gFontMode != (u16)o->m_40 || gFontGrey != (u16)o->m_42) {
                gFontMode = o->m_40;
                gFontGrey = o->m_42;
                FontSetColour();
            }
            FontDraw((Font *)font, (char *)o->m_text, o->m_sx, o->m_sy, h);
        }
    }
    return r;
}

void HudTextDraw(HudItem *o, int a) {
    HUD_VCALL2(o, 8, a, 0);
}

void HudTextRelease(HudText *o) {
    HudTextPoolRemove((HudTextPool *)&gHudTextsSmall, o->m_slot);
    o->m_text = 0;
    o->m_slot = -1;
}

HudTextPool *HudTextPoolInit(HudTextPool *t) {
    t->m_items = 0;
    t->m_buf = 0;
    t->m_end = 0;
    HudTextPoolFree(t);
    return t;
}

void HudTextPoolDelete(HudTextPool *t, int flags) {
    HudTextPoolFree(t);
    if (flags & 1) {
        __builtin_delete(t);
    }
}

void HudTextPoolFree(HudTextPool *t) {
    t->m_count = 0;
    t->m_size = 0;
    if (t->m_items) {
        __builtin_vec_delete(t->m_items);
        t->m_items = 0;
    }
    if (t->m_buf) {
        __builtin_vec_delete(t->m_buf);
        t->m_buf = 0;
    }
    t->m_end = 0;
}

void HudTextPoolAlloc(HudTextPool *t, int n, short m) {
    HudText *a;
    HudText *q;
    int i;
    short k = n;

    t->m_count = n;
    t->m_size = m;
    a = (HudText *)__builtin_vec_new(k * sizeof(HudText));
    q = a;
    i = k - 1;
    if (i >= 0) {
        do {
            HudTextInit(q);
            q++;
        } while (--i != -1);
    }
    t->m_items = a;
    t->m_end = t->m_buf = (char *)__builtin_vec_new(t->m_size);
}

/* A text kept for the first text whose virtual function 6 returns 0: copied into the buffer's
 * free space when it fits; the text's index, or -1. */
int HudTextPoolAdd(HudTextPool *o, char *t, int len) {
    int r = -1;

    if (t && o->m_buf) {
        r = HudTextFirstUnused(o->m_items, o->m_count);
        if (len == -1) {
            len = strlen(t);
        }
        if (r != -1 && len < (int)(o->m_buf + o->m_size - o->m_end)) {
            ((HudText *)((r * 5 << 4) + (u8 *)o->m_items))->m_text = (int)o->m_end;
            strcpy(o->m_end, t);
            o->m_end += len + 1;
        }
    }
    return r;
}

/* A text's string taken out of the buffer: the strings after it moved down over it and their
 * texts' pointers moved with them. */
void HudTextPoolRemove(HudTextPool *o, int k) {
    if (k >= 0 && k < o->m_count) {
        HudText *s = &o->m_items[k];
        int n = 0;

        if (s->m_text) {
            int i;
            HudText *e;
            char *d, *f;

            n = strlen((char *)s->m_text) + 1;
            for (i = 0, e = o->m_items; i < o->m_count; i++, e++) {
                if (i != k && (u32)s->m_text < (u32)e->m_text) {
                    e->m_text -= n;
                }
            }
            for (d = (char *)s->m_text, f = d + n; d < o->m_end; d++, f++) {
                *d = *f;
            }
        }
        s->m_text = 0;
        s->m_slot = -1;
        o->m_end -= n;
    }
}

HudSprite *HudSpriteInit(HudSprite *o) {
    HudItemInit(o);
    o->m_vt = gHudSpriteVtable;
    HudSpriteReset(o);
    return o;
}

void HudSpriteReset(HudSprite *o) {
    HudItemReset(o);
    o->m_kind = 2;
    o->m_image = -1;
}

int HudSpriteDraw(HudSprite *o, int a) {
    int r = 0;

    if (HudItemDraw(o, a)) {
        D_800C885C = o->m_40;
        D_800C885D = o->m_42;
        D_800C8860 = o->m_colour;
        r = func_80077BE4(D_800CC030[o->m_image], o->m_align, o->m_sx, o->m_sy);
        if (!r) {
            HUD_VCALLV(o, 5);
        }
    }
    return r;
}

HudList *HudListInit(HudList *p) {
    p->m_items = 0;
    p->m_count = 0;
    p->m_free = -1;
    return p;
}

void HudListAlloc(HudList *c, int n) {
    if (n > 0) {
        if (n > 16) {
            n = 16;
        }
        c->m_items = (HudItem **)__builtin_vec_new(n * 4);
        c->m_count = n;
        memset(c->m_items, 0, n * 4);
        HudListClear(c);
        c->m_free = HudListFirstFree(c);
    }
}

/* s put in the first free place, with its kind and id; its index, or -1. */
int HudListAdd(HudList *c, int a, HudItem *s, short b) {
    int r = -1;

    if (c->m_free != -1 && s) {
        r = c->m_free;
        c->m_items[r] = s;
        s->m_added = gTimerRunTime;
        s->m_screen = a;
        s->m_id = b;
        HUD_VCALLV(s, 4);
        c->m_free = HudListFirstFree(c);
    }
    return r;
}

/* A text shown: its string kept in gHudTexts' buffer, the text added to the list,
 * given its position and colour; 0 when either is full. */
HudText *HudListAddText(HudList *c, int a, char *t, int x, int y, int col, short h) {
    HudText *s = 0;
    int r = -1;

    if (t) {
        int k = HudTextPoolAdd((HudTextPool *)&gHudTextsSmall, t, -1);

        if (k != -1) {
            s = (HudText *)((k * 5 << 4) + (u8 *)gHudTextItems);
            r = HudListAdd(c, a, s, h);
            if (r != -1) {
                s->m_x = x;
                s->m_y = y;
                s->m_colour = col;
                s->m_life = -1;
                s->m_slot = k;
            } else {
                HudTextPoolRemove((HudTextPool *)&gHudTextsSmall, k);
            }
        }
    }
    if (r == -1) {
        s = 0;
    }
    return s;
}

/* The item at i released and its place freed. */
void HudListRemove(HudList *c, int i) {
    if (i >= 0 && i < c->m_count) {
        HudItem *s = c->m_items[i];

        if (s) {
            HUD_VCALLV(s, 5);
        }
        c->m_items[i] = 0;
        c->m_free = i;
    }
}

/* The items with this id removed. */
void HudListRemoveId(HudList *c, int id) {
    int i = c->m_count - 1;
    HudItem **p = &c->m_items[i];

    if (i > 0) {
        do {
            if (*p && (*p)->m_id == id) {
                HudListRemove(c, i);
            }
            p--;
        } while (--i >= 0);
    }
}

/* An item with this id in the list. */
int HudListHasId(HudList *c, int id) {
    int i = c->m_count - 1;
    HudItem **p = &c->m_items[i];

    if (i > 0) {
        do {
            if (*p && (*p)->m_id == id) {
                return 1;
            }
            p--;
        } while (--i >= 0);
    }
    return 0;
}

/* Every item, from the last; none when there's only one (i > 0 is tested
 * before a loop that runs down to 0). */
void HudListClear(HudList *c) {
    int i = c->m_count - 1;

    if (i > 0) {
        do {
            HudListRemove(c, i);
        } while (--i >= 0);
    }
}

/* The first free place in the list, or -1. */
int HudListFirstFree(HudList *c) {
    int r = -1;

    if (c->m_items) {
        int n = c->m_count;
        int i = 0;
        HudItem **p = c->m_items;

        if (n > 0) {
            if (!*p++) {
                r = 0;
                goto done;
            }
            do {
                if (--n == 0) {
                    goto done;
                }
                i++;
            } while (*p++);
            r = i;
        }
    }
done:
    return r;
}

/* Each item from the last: removed when forced, or when its time is up (-1 always, 0
 * never), else its virtual function 2 called with the time. */
void HudListUpdate(HudList *c, int force) {
    if (c->m_items) {
        int now = gTimerRunTime;
        int i = c->m_count - 1;
        HudItem **p = &c->m_items[i];

        do {
            HudItem *o = *p;

            if (o) {
                int t = o->m_life;

                if (force || (t != 0 && (t == -1 || o->m_added + t < now))) {
                    HudListRemove(c, i);
                } else {
                    ((void (*)(void *, int))o->m_vt[2].m_func)((char *)o + o->m_vt[2].m_delta, now);
                }
            }
            p--;
        } while (--i >= 0);
    }
}

/* The list's items of a screen drawn: the GTE's matrix set once, each drawn (its virtual
 * function 3) with that player's view, or gScreen for the camera's own. */
void HudListDraw(HudList *c, int id) {
    int cam = gDisplay->m_screens.m_cur;
    int set = 0;

    if (c->m_items) {
        HudItem **p = c->m_items;
        int n = c->m_count - 1;

        do {
            HudItem *o = *p;

            if (o && o->m_vt[6].m_func((char *)o + o->m_vt[6].m_delta) && (s8)o->m_screen == id) {
                void *v;

                if (!set) {
                    func_80079AE4(0, 0x80000);
                    set = 1;
                }
                if (cam != id) {
                    DisplayVtEntry *e = &gDisplay->m_vt[14];

                    v = ((void *(*)(void *, int))e->m_func)((char *)gDisplay + e->m_delta, id);
                } else {
                    v = gScreen;
                }
                ((int (*)(void *, void *))o->m_vt[3].m_func)((char *)o + o->m_vt[3].m_delta, v);
            }
            p++;
        } while (--n);
    }
}

HudFeedSlot *HudFeedSlotInit(HudFeedSlot *p) {
    p->m_item = 0;
    p->m_state = 0;
    p->m_number = -1;
    p->m_prev = 0;
    p->m_next = 0;
    p->m_life = 0;
    return p;
}

void HudFeedSlotDraw(HudFeedSlot *r, int a) {
    HUD_VCALL2(r->m_item, 8, a, (int)&r->m_0C);
}

HudFeed *HudFeedInit(HudFeed *p) {
    p->m_screen = -1;
    p->m_serial = 0;
    p->m_slots = 0;
    p->m_count = 0;
    p->m_first = 0;
    p->m_last = 0;
    p->m_view = 0;
    p->m_nextX = 0;
    return p;
}

void HudFeedDelete(HudFeed *p, int flags) {
    HudFeedFree(p);
    if (flags & 1) {
        __builtin_delete(p);
    }
}

void HudFeedFree(HudFeed *p) {
    if (p->m_slots) {
        __builtin_vec_delete(p->m_slots);
        p->m_slots = 0;
    }
}

void HudFeedAlloc(HudFeed *p, int n) {
    HudFeedSlot *a;
    HudFeedSlot *q;
    int i;

    if (n > 16) {
        n = 16;
    }
    p->m_count = n;
    a = (HudFeedSlot *)__builtin_vec_new(n * sizeof(HudFeedSlot));
    q = a;
    i = n - 1;
    if (i >= 0) {
        do {
            HudFeedSlotInit(q);
            q++;
        } while (--i != -1);
    }
    p->m_slots = a;
}

void HudFeedSetScreen(HudFeed *p, int a) {
    p->m_screen = a;
    p->m_view = 0;
}

/* A feed drawn: its player's screen looked up once, each of its texts drawn on it (one shown
 * only when its mask is on), then a dark box over the view's area
 * (gouraud, semi-transparent) and its mode. */
void HudFeedDraw(HudFeed *g) {
    HudFeedSlot *e = g->m_first;

    if (e) {
        DisplayVtEntry *v = &gDisplay->m_vt[14];
        int h = ((int (*)(void *, int))v->m_func)((char *)gDisplay + v->m_delta, g->m_screen);
        RECT r;
        u32 *p;
        u32 grey;
        u32 *q;

        if (!g->m_view) {
            g->m_view = (Screen *)h;
        }
        do {
            int k = e->m_state;

            if (k) {
                if (k != 2 || (e->m_item->m_mask & gModuleAdding->m_04)) {
                    HudFeedSlotDraw(e, h);
                }
            }
            e = e->m_next;
        } while (e);
        ScreenGetRect((Screen *)h, &r);
        r.h += r.y;
        r.w = g->m_last->m_0C + g->m_last->m_10;
        p = (u32 *)gPacketNext;
        grey = 0x808080; // in a variable: loaded before the code word
        p[0] = 0x08000000;
        p[1] = 0x3A808080;
        p[3] = 0;
        p[5] = grey;
        p[7] = 0;
        p[2] = (u16)r.x | (r.y << 16);
        p[4] = (u16)r.w | (r.y << 16);
        p[6] = (u16)r.x | (r.h << 16);
        p[8] = (u16)r.w | (r.h << 16);
        ADD_PRIM44_E(gOt + 1, gPacketNext);
        // The mode packet through a pointer of its own, copied from the reloaded global
        q = (u32 *)gPacketNext;
        q[9] = 0x01000000;
        q += 9;
        q[1] = 0xE1000240;
        gPacketNext = (u8 *)q;
        ADD_PRIM44_E(gOt + 1, q);
        // In a do { } while (0): the pointer then takes $v0 (19 off without)
        do {
            q += 2;
        } while (0);
        gPacketNext = (u8 *)q;
    }
}

void HudFeedSlotIn(HudFeed *x, HudFeedSlot *r, int a) {
    HUD_VCALL1(r->m_item, 2, a);
    if (r->m_item->m_moveEnd == r->m_item->m_moveStart) {
        r->m_item->m_added = a;
        r->m_item->m_life = r->m_life;
        r->m_state = 2;
    }
}

/* The file's data: the items' vtables (0x800C769C-0x800C7764), written at its end. */
extern "C" {
VtEntry gHudSpriteVtable_def[8] __asm__("gHudSpriteVtable") = {
    VT_NONE,
    VT_FUNC(HudSpriteReset),
    VT_FUNC(HudItemUpdate),
    VT_FUNC(HudSpriteDraw),
    VT_FUNC(HudItemAdded),
    VT_FUNC(HudItemRelease),
    VT_FUNC(HudSpriteIsUsed),
    VT_FUNC(HudItemPlace),
};
VtEntry gHudTextVtable_def[9] __asm__("gHudTextVtable") = {
    VT_NONE,
    VT_FUNC(HudTextReset),
    VT_FUNC(HudItemUpdate),
    VT_FUNC(HudTextDraw),
    VT_FUNC(HudItemAdded),
    VT_FUNC(HudTextRelease),
    VT_FUNC(HudTextIsUsed),
    VT_FUNC(HudItemPlace),
    VT_FUNC(HudTextDrawAt),
};
VtEntry gHudItemVtable_def[8] __asm__("gHudItemVtable") = {
    VT_NONE,
    VT_FUNC(HudItemReset),
    VT_FUNC(HudItemUpdate),
    VT_FUNC(HudItemDraw),
    VT_FUNC(HudItemAdded),
    VT_FUNC(HudItemRelease),
    VT_FUNC(HudItemIsUsed),
    VT_FUNC(HudItemPlace),
};
}

/* Was chunk_45: the HUD's feed and its static initializer (docs/matching/issue-46-langimg-chunk45.md) */

/* A shown text past its time: it slides down and out, the ones after it move up into its place. */
void HudFeedSlotShown(HudFeed *o, HudFeedSlot *s, int x) {
    HudText *v;
    HudFeedSlot *p;

    HUD_VCALLV1(s->m_item, 2, x);
    v = s->m_item;
    if (v->m_added + v->m_life < x) {
        s->m_state = 3;
        HudItemMoveTo(v, v->m_x, v->m_y + 30, 0, 150);
        for (p = s->m_next; p; p = p->m_next) {
            if ((u32)(p->m_state - 1) < 2) {
                HudText *w = p->m_item;

                p->m_x = p->m_x - (10 + s->m_10);
                HudItemMoveTo(p->m_item, p->m_x, w->m_y, 0, 90);
            }
        }
        if (s == o->m_last && s == o->m_first) {
            o->m_nextX = 0;
        } else {
            o->m_nextX = o->m_nextX - (10 + s->m_10);
        }
    }
}

void HudFeedSlotOut(HudFeed *o, HudFeedSlot *s, int a) {
    HUD_VCALLV1(s->m_item, 2, a);
    if (s->m_item->m_moveEnd == s->m_item->m_moveStart) {
        HudFeedRemove(o, s);
    }
}

/* Each slot updated by its state. */
void HudFeedUpdate(HudFeed *o) {
    int n = o->m_count;
    HudFeedSlot *p;
    int x;

    if (n > 0) {
        p = o->m_slots;
        x = gTimerRunTime;
        do {
            switch (p->m_state) {
            case 0: // free
                break;
            case 1:
                HudFeedSlotIn(o, p, x);
                break;
            case 2:
                HudFeedSlotShown(o, p, x);
                break;
            case 3:
                HudFeedSlotOut(o, p, x);
                break;
            }
            p++;
        } while (--n);
    }
}

/* A text added at the end of the feed (its string kept in gHudTexts), sliding in from the
 * screen's right edge over d frames; its number, or -1. */
int HudFeedAdd(HudFeed *o, char *a, int b, int c, int d, int e, int f, int g) {
    int r = -1;
    int i = HudFeedFirstFree(o);
    HudFeedSlot *s;
    HudFeedSlot *p;
    HudText *v;
    int len;
    int x;
    int k;

    if (i != -1) {
        s = &o->m_slots[i];
        len = 0x200;
        x = o->m_nextX;
        if (o->m_view) {
            len = o->m_view->w;
        }
        k = HudTextPoolAdd((HudTextPool *)&gHudTextsSmall, a, -1);
        if (k != -1) {
            v = &gHudTextItems[k];
            v->m_x = len;
            v->m_y = 0;
            v->m_colour = d;
            v->m_life = r;
            v->m_slot = k;
            v->m_font = c;
            v->m_align = e;
            v->m_mask = g;
            s->m_item = v;
            r = o->m_serial++;
            s->m_number = r;
            s->m_x = x;
            s->m_state = 1;
            s->m_life = b;
            s->m_12 = 0;
            s->m_10 = 0;
            s->m_0E = 0;
            s->m_0C = 0;
            s->m_next = 0;
            s->m_prev = o->m_last;
            if (o->m_last) {
                o->m_last->m_next = s;
            }
            o->m_last = s;
            if (!o->m_first) {
                o->m_first = s;
            }
            p = o->m_last;
            if (f < 0) {
                f = 0;
            }
            HudItemMoveTo(s->m_item, x, s->m_item->m_y, 0, (short)f);
            p->m_10 =
                FontTextWidth((Font *)D_800CC030[p->m_item->m_font], (char *)p->m_item->m_text);
            o->m_nextX = 0;
            if (p) {
                o->m_nextX = p->m_x + p->m_10 + 10;
            }
        }
    }
    return r;
}

/* A slot released and taken out of the list. */
void HudFeedRemove(HudFeed *o, HudFeedSlot *s) {
    if (s->m_state) {
        s->m_state = 0;
        HUD_VCALLV(s->m_item, 5);
        if (s->m_prev) {
            s->m_prev->m_next = s->m_next;
        }
        if (s->m_next) {
            s->m_next->m_prev = s->m_prev;
        }
        if (!s->m_prev) {
            o->m_first = s->m_next;
        }
        if (!s->m_next) {
            o->m_last = s->m_prev;
        }
    }
}

/* Every slot released. */
void HudFeedClear(HudFeed *s) {
    int i;
    int n = s->m_count;
    HudFeedSlot *p;

    if (n > 0) {
        p = s->m_slots;
        i = 0;
        do {
            if (p->m_item) {
                HUD_VCALLV(p->m_item, 5);
            }
            p->m_state = 0;
            i++;
            p++;
        } while (i < n);
    }
    s->m_first = 0;
    s->m_last = 0;
    s->m_nextX = 0;
}

/* The first free slot, or -1. */
int HudFeedFirstFree(HudFeed *s) {
    int i;
    int n = s->m_count;
    HudFeedSlot *p;

    if (n > 0) {
        p = s->m_slots;
        i = 0;
        do {
            if (!p->m_state) {
                return i;
            }
            i++;
            p++;
        } while (i < n);
    }
    return -1;
}

/* The first of n texts not in use (their virtual function 6), or -1. */
int HudTextFirstUnused(HudText *o, int n) {
    int r = -1;
    int i = 0;
    int k = n;
    HudText *p = o;

    if (k > 0) {
        while (HUD_VCALL(p, 6)) {
            i++;
            p++;
            if (--k == 0) {
                goto done;
            }
        }
        r = i;
    }
done:
    return r;
}

/* The last user gone, gHudTexts released. */
void HudStaticFini(void) {
    if (--gHudUsers == 0) {
        HudTextPoolDelete((HudTextPool *)&gHudTextsSmall, 2);
    }
}

void HudStaticInit(void) {
    int i;
    HudSprite *u;

    if (++gHudUsers == 1) {
        HudTextPoolInit((HudTextPool *)&gHudTextsSmall);
    }
    if (++gHudSpriteUsers == 1) {
        for (u = (HudSprite *)&gHudSpritesSmall, i = 3; i != -1; i--, u++) {
            HudSpriteInit(u);
        }
    }
}

int HudSpriteIsUsed(HudSprite *o) {
    return o->m_image != -1;
}

int HudTextIsUsed(HudText *o) {
    return o->m_text != 0;
}

int HudItemIsUsed(void) {
    return 1;
}

/* The end of the HUD's file (chunk_44c and this chunk up to HudStaticInit,
 * its static initializer): its uninitialized globals, this file's .sbss
 * (0x800CB478; docs/data_map.md, ".bss"), defined under names of their own so
 * the order is theirs: gHudTexts and gHudSprites on 8 after a word. */
extern "C" {
HudList *gHud_def asm("gHud"); // the items shown
HudTextPool gHudTexts_def asm("gHudTexts");
int gHudSpriteUsers_def asm("gHudSpriteUsers");
HudSprite gHudSprites_def[4] asm("gHudSprites");
int gHudUsers_def asm("gHudUsers");
}
// gHudTexts' m_items, as chunks 44c and 45 read it
__asm__(".globl gHudTextItems");
SECOND_NAME("gHudTextItems", "gHudTexts + 4");

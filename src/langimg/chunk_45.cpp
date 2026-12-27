#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/timer.h"
#include "langimg/hud.h"

/* (docs/matching/issue-46-langimg-chunk45.md) */

extern "C" {
// An animation channel (0x1C bytes)
struct AnimChan {
    int m_00, m_04;
    int m_08, m_0C; // 0x3AE, 0x333 to start with
    int m_10;
    int m_14, m_18;
};

extern int D_800CC030[];
AnimChan *func_8006BB70(AnimChan *c);
void func_8006BB9C(AnimChan *c, int a);
}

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

/* The channel's constructor. */
AnimChan *func_8006BB70(AnimChan *c) {
    func_8006BB9C(c, 0);
    return c;
}

void func_8006BB9C(AnimChan *c, int a) {
    c->m_00 = a;
    c->m_04 = a;
    c->m_10 = a;
    c->m_14 = 0;
    c->m_18 = 0;
    c->m_08 = 0x3AE;
    c->m_0C = 0x333;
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

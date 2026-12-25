#include "common.h"
#include "langimg/frame.h"
#include "langimg/timer.h"
#include "langimg/menu.h"

extern char D_800C4E14[];
extern char gPageListName[];
extern int gSceneKeyTaken[]; // by player: its press or back key handled this frame
// The same table declared 8 bytes long: as -G8 small data, GCC adds the index
// before loading its address, as the original
extern int gSceneKeyTakenArr[2] __asm__("gSceneKeyTaken");

extern "C" {
int sprintf(char *buf, const char *fmt, ...);
extern int D_800C89D0;
extern u8 D_800C89D4, D_800C89D5;
extern u8 D_800C885C, D_800C885D;
extern void *D_800C8C0C;
void func_80077BE4(void *img, int a, int x, int y);
void *func_80086A38(void *b, int id);
void func_80080F30(void *font, void *t, int x, int y);
void func_80080F8C(void);
}

// ui.h's ADD_PRIM: links packet p in at ordering table entry ot (lwl/swl on the links' 3 bytes)
#define ADD_PRIM22(ot, p) \
    do { \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    } while (0)
// The same as a statement expression (as ui.h's ADD_PRIM_E)
#define ADD_PRIM22E(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })
#define XY22(x, y) (((x) & 0xFFFF) | ((y) << 16))

int SceneDisp(Scene *g) {
    if (g) {
        ScenePage *v;

        if (g->m_state == 1 || g->m_state == 4) {
            v = g->m_prev;
        } else {
            v = g->m_page;
        }
        if (v && v->m_onDisp) {
            v->m_onDisp(g);
        }
    }
    return 1;
}

/* An entry of a named list, by number. */
int ScriptPageDLInt(Scene *g, int *sp) {
    int r = 0;
    ScenePage *v;
    int i;
    char buf[24];
    SceneList *it;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    i = sp[-1];
    sprintf(buf, D_800C4E14, sp[-2]);
    it = PageFindList(v, buf);
    if (it) {
        r = ((int *)it->m_data)[i];
    }
    return r;
}

int ScriptIf(Scene *g, int *sp) {
    return sp[-3] ? sp[-2] : sp[-1];
}

int ScriptChangePage(Scene *g, int *sp) {
    ScenePage *v;
    int f;
    int a;
    int i;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    a = sp[-2];
    i = sp[-1];
    if (!(f & 0x100) && a) {
        g->m_flags = f | 0x100;
        if (i == -1) {
            g->m_flags = f | 0x104;
        } else {
            SceneList *it = PageFindList(v, gPageListName);

            if (it) {
                SceneOpenPage(g, (char *)it->m_data + i * 32, 0);
            }
        }
    }
    return 0;
}

int ScriptCondChangePage(Scene *g, int *sp) {
    ScenePage *v;
    int f;
    int c;
    int i;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    c = sp[-3];
    if (!(f & 0x100)) {
        g->m_flags = f | 0x100;
        if (c) {
            i = sp[-2];
        } else {
            i = sp[-1];
        }
        if (i == -1) {
            g->m_flags |= 4;
        } else {
            SceneList *it = PageFindList(v, gPageListName);

            if (it) {
                SceneOpenPage(g, (char *)it->m_data + i * 32, 0);
            }
        }
    }
    return 0;
}

int ScriptGoBackPage(Scene *g, int *sp) {
    int f = g->m_flags;
    int r = sp[-1];

    if (!(f & 0x100) && r) {
        g->m_flags = f | 0x100;
        SceneBack(g, 1);
    }
    return r;
}

int ScriptEndMenu(Scene *g, int *sp) {
    int r = sp[-1];
    int f = g->m_flags;

    if (!(f & 0x100) && r) {
        g->m_flags = f | 0x104;
    }
    return r;
}

int ScriptPlaySnd(Scene *g, int *sp) {
    int r = sp[-2];

    if (r) {
        ScenePlaySound(g, -1, g->m_sounds[sp[-1]]);
    }
    return r;
}

int ScriptCondPlaySnd(Scene *g, int *sp) {
    int r = sp[-3];

    if (r) {
        ScenePlaySound(g, -1, g->m_sounds[sp[-2]]);
    } else {
        ScenePlaySound(g, -1, g->m_sounds[sp[-1]]);
    }
    return r;
}

void SceneKeyClear(Scene *g, int *sp, int *p) {
    int i = *p;

    // A permuter workaround: the load before the table's address
    do {
    } while (0);
    gSceneKeyTaken[i - 1] = 0;
}

/* Once per player (gSceneKeyTaken): with the key 0xFF in mode 5, the view's
 * three entries' letters stepped up; in mode 0, the entries whose number
 * is the key started. */
void SceneKeyPress(int *p, int x, ScenePlayer *c) {
    ScenePlayer *cc = c;
    Scene *g = cc->m_scene;
    ScenePage *v;
    int i;
    int f;
    int k;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    i = 0;
    if (gSceneKeyTakenArr[cc->m_bit - 1]) {
        return;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    if (g->m_state == 5 && k == 0xFF) {
        for (; i < 3; i++) {
            WidgetList *o = PageGroupList(v, i, cc->m_bit);

            if (o) {
                if (!(o->m_key.m_players & cc->m_bit)) {
                    return;
                }
                WidgetListTextNext(o, g);
            }
        }
    } else {
        if (g->m_state) {
            return;
        }
        for (i = 0; i < 3; i++) {
            WidgetList *o = PageGroupList(v, i, cc->m_bit);

            if (o) {
                if (!(o->m_key.m_players & cc->m_bit)) {
                    return;
                }
                if (k == o->m_key.m_key) {
                    ScenePress(g, o);
                }
            }
        }
    }
    SceneSetButtonImage(g);
    gSceneKeyTakenArr[cc->m_bit - 1] = 1;
}

/* As SceneKeyPress, unless the flag 0x200 is set: the letters stepped
 * down, or SceneBackKey for each entry and again for those whose number
 * (0xFE for 0xFF) is the key. */
void SceneKeyBack(int *p, int x, ScenePlayer *c) {
    Scene *g = c->m_scene;
    ScenePage *v;
    int i;
    int f;
    int k;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    i = 0;
    f = g->m_flags;
    k = *p;
    if (f & 0x200) {
        return;
    }
    if (gSceneKeyTakenArr[c->m_bit - 1]) {
        return;
    }
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    if (g->m_state == 5 && k == 0xFF) {
        for (; i < 3; i++) {
            WidgetList *o = PageGroupList(v, i, c->m_bit);

            if (o) {
                if (!(o->m_key.m_players & c->m_bit)) {
                    return;
                }
                WidgetListTextPrev(o, g);
            }
        }
    } else {
        if (g->m_state) {
            return;
        }
        for (i = 0; i < 3; i++) {
            WidgetList *o = PageGroupList(v, i, c->m_bit);

            if (o) {
                int n;

                if (!(o->m_key.m_players & c->m_bit)) {
                    return;
                }
                SceneBackKey(g, o);
                n = o->m_key.m_key;
                if (n == 0xFE) {
                    n = 0xFF;
                }
                if (k == n) {
                    SceneBackKey(g, o);
                }
            }
        }
    }
    SceneSetButtonImage(g);
    gSceneKeyTakenArr[c->m_bit - 1] = 1;
}

void SceneKeyLeft(int *p, int x, ScenePlayer *c) {
    Scene *g = c->m_scene;
    ScenePage *v;
    int f;
    int k;
    WidgetList *o;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    if (g->m_state == 8) {
        return;
    }
    if (g->m_state != 0) {
        return;
    }
    o = PageGroupList(v, 0, c->m_bit);
    if (o) {
        int n;

        if (!(o->m_key.m_players & c->m_bit)) {
            return;
        }
        n = o->m_key.m_key;
        if (!n) {
            n = 0xFF;
        }
        if (k == n) {
            WidgetListFocusPrev(o, g);
        }
    }
    SceneSetButtonImage(g);
}

void SceneKeyRight(int *p, int x, ScenePlayer *c) {
    Scene *g = c->m_scene;
    ScenePage *v;
    int f;
    int k;
    WidgetList *o;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    if (g->m_state == 8) {
        return;
    }
    if (g->m_state != 0) {
        return;
    }
    o = PageGroupList(v, 0, c->m_bit);
    if (o) {
        int n;

        if (!(o->m_key.m_players & c->m_bit)) {
            return;
        }
        n = o->m_key.m_key;
        if (!n) {
            n = 0xFF;
        }
        if (k == n) {
            WidgetListFocusNext(o, g);
        }
    }
    SceneSetButtonImage(g);
}

void SceneKeyUp(int *p, int x, ScenePlayer *c) {
    ScenePlayer *cc = c;
    Scene *g = cc->m_scene;
    ScenePage *v;
    int f;
    int k;
    int mode;
    WidgetList *o;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    mode = g->m_state;
    if (mode == 5) {
        o = PageGroupList(v, 1, cc->m_bit);
        if (o) {
            int go;

            if (!(o->m_key.m_players & cc->m_bit)) {
                return;
            }
            go = 0;
            switch (k) {
            case 0xFF:
                go = 1;
                g->m_10 = gTimerElapsed;
                break;
            case 0xFE:
                if (!g->m_10 || g->m_10 > 800) {
                    int t = g->m_14;

                    if (t > 100) {
                        g->m_14 = 0;
                        go = 1;
                        t = 0;
                    }
                    {
                        int n = t + gTimerElapsed;

                        g->m_10 = 0;
                        g->m_14 = n;
                    }
                } else {
                    g->m_10 += gTimerElapsed;
                }
                break;
            case 0:
                g->m_10 = 0;
                break;
            }
            if (go) {
                WidgetListLetterUp(o, g);
                SceneSetButtonImage(g);
            }
        }
    }
    if (mode == 8) {
        return;
    }
    if (mode != 0) {
        return;
    }
    o = PageGroupList(v, 1, cc->m_bit);
    if (o) {
        int n;

        if (!(o->m_key.m_players & cc->m_bit)) {
            return;
        }
        n = o->m_key.m_key;
        if (!n) {
            n = 0xFF;
        }
        if (k == n) {
            WidgetListFocusPrev(o, g);
        }
    }
    SceneSetButtonImage(g);
}

void SceneKeyDown(int *p, int x, ScenePlayer *c) {
    ScenePlayer *cc = c;
    Scene *g = cc->m_scene;
    ScenePage *v;
    int f;
    int k;
    int mode;
    WidgetList *o;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    mode = g->m_state;
    if (mode == 5) {
        o = PageGroupList(v, 1, cc->m_bit);
        if (o) {
            int go;

            if (!(o->m_key.m_players & cc->m_bit)) {
                return;
            }
            go = 0;
            switch (k) {
            case 0xFF:
                go = 1;
                g->m_10 = gTimerElapsed;
                break;
            case 0xFE:
                if (!g->m_10 || g->m_10 > 800) {
                    int t = g->m_14;

                    if (t > 100) {
                        g->m_14 = 0;
                        go = 1;
                        t = 0;
                    }
                    {
                        int n = t + gTimerElapsed;

                        g->m_10 = 0;
                        g->m_14 = n;
                    }
                } else {
                    g->m_10 += gTimerElapsed;
                }
                break;
            case 0:
                g->m_10 = 0;
                break;
            }
            if (go) {
                WidgetListLetterDown(o, g);
                SceneSetButtonImage(g);
            }
        }
    }
    if (mode == 8) {
        return;
    }
    if (mode != 0) {
        return;
    }
    o = PageGroupList(v, 1, cc->m_bit);
    if (o) {
        int n;

        if (!(o->m_key.m_players & cc->m_bit)) {
            return;
        }
        n = o->m_key.m_key;
        if (!n) {
            n = 0xFF;
        }
        if (k == n) {
            WidgetListFocusNext(o, g);
        }
    }
    SceneSetButtonImage(g);
}

void SceneKeysInit(Scene *g) {
    SceneSetKey(g, 0, 0, 0);
    g->m_players[0].m_bit = 1;
    g->m_players[0].m_scene = g;
    g->m_keys[0].m_00 = (int)&g->m_players[0];
    SceneSetKey(g, 1, 0, SceneKeyUp);
    SceneSetKey(g, 2, 0, SceneKeyDown);
    SceneSetKey(g, 4, 0, SceneKeyLeft);
    SceneSetKey(g, 3, 0, SceneKeyRight);
    SceneSetKey(g, 5, 0, SceneKeyPress);
    SceneSetKey(g, 6, 0, SceneKeyBack);
    SceneSetKey(g, 21, 0, (SceneKeyFn)SceneKeyClear);
    SceneSetKey(g, 0, 1, 0);
    g->m_players[1].m_bit = 2;
    g->m_players[1].m_scene = g;
    g->m_keys[1].m_00 = (int)&g->m_players[1];
    SceneSetKey(g, 1, 1, SceneKeyUp);
    SceneSetKey(g, 2, 1, SceneKeyDown);
    SceneSetKey(g, 4, 1, SceneKeyLeft);
    SceneSetKey(g, 3, 1, SceneKeyRight);
    SceneSetKey(g, 5, 1, SceneKeyPress);
    SceneSetKey(g, 6, 1, SceneKeyBack);
    SceneSetKey(g, 21, 1, (SceneKeyFn)SceneKeyClear);
    SceneSetButtonImage(g);
}

/* The state from the view's pairs of entries. */
void SceneSetButtonImage(Scene *g) {
    ScenePage *v = g->m_page;
    int i;
    WidgetList *o;

    if (!v) {
        return;
    }
    g->m_image = 0;
    for (i = 0; i < v->m_views + 1; i++) {
        o = PageGroupList(v, 1, i + 1);
        if (o && o->m_wrap != -1 && WidgetListActive(o, 1)) {
            g->m_image = 3;
        }
        o = PageGroupList(v, 0, i + 1);
        if (o && o->m_wrap != -1 && WidgetListActive(o, 0)) {
            if (g->m_image == 3) {
                g->m_image = 1;
            } else {
                g->m_image = 2;
            }
        }
    }
}

// The shape is the original's (the id's two calls merged, the element's state read through it each time); the second packet word's store in a do { } while (0) (tools/sweep.py dowhile) gave the next packets' registers; the draw mode's word in a local before the call put every instruction in place, and the first link as a statement expression (ADD_PRIM22E) gave two of its registers (21 off); left: the first loop's counter and flag zeroed in the other order, and the links' registers (the original's asm outputs come after the pointer and the mode in local alloc's order).
// Group 2i: p's assignment before SetDM22 in a do { } while (0): 21 to 19.
// Group 2m: the second scan's flag a variable of its own (found2): the first loop's flag and
// counter are zeroed in the original's order; and the draw mode packet (an inline before)
// written out (p[6] = tag, p += 6, p[1] = mode),
// the pointer kept in one register as the original: 17 off, no opcode out of place. Left:
// the links' registers and the draw mode packet's pointer ($a1 where the original has $v0).
// Group 3ai: matched with the mode packet written as chunk_44's HudFeedDraw (matched) writes it.
void SceneDrawButtons(Scene *g) {
    int mode = g->m_state;

    if ((mode == 0 || mode == 5) && (g->m_flags & 0x40)) {
        void *img = 0;
        void *font;

        switch (g->m_image) {
        case 0:
            img = g->m_images[0];
            break;
        case 1:
            img = g->m_images[1];
            break;
        case 2:
            img = g->m_images[2];
            break;
        case 3:
            img = g->m_images[3];
            break;
        case 4:
            img = g->m_images[4];
            break;
        case 5:
            img = g->m_images[5];
            break;
        case 6:
            img = g->m_images[6];
            break;
        case 7:
            img = g->m_images[7];
            break;
        }
        font = g->m_font;
        if (font) {
            ScenePage *v;
            void *t;
            int found, i, found2;

            if (mode == 1 || mode == 4) {
                v = g->m_prev;
            } else {
                v = g->m_page;
            }
            D_800C89D0 = 0x100;
            if (D_800C89D4 || D_800C89D5 != 0x80) {
                D_800C89D4 = 0;
                D_800C89D5 = 0x80;
                func_80080F8C();
            }
            D_800C885C = 0;
            D_800C885D = 0x80;
            if (img) {
                func_80077BE4(img, 0x120, g->m_C8, g->m_D4);
                t = func_80086A38(D_800C8C0C, g->m_18);
                if (t) {
                    func_80080F30(font, t, g->m_C8 + 5, g->m_D4);
                }
            }
            found = 0;
            for (i = 0; i < (v->m_views + 1) * 3; i++) {
                WidgetList *o = PageGroupList(v, i, 0);

                if (o && o->m_count && (o->m_widgets[o->m_focus]->m_flags & 0xF) == 1) {
                    found = 1;
                }
            }
            if (found) {
                if (g->m_images[8]) {
                    func_80077BE4(g->m_images[8], 0x120, g->m_D0, g->m_D4);
                }
                t = func_80086A38(D_800C8C0C, g->m_1C);
                if (t) {
                    func_80080F30(font, t, g->m_D0 + 5, g->m_D4);
                }
            }
            found2 = 0;
            if (g->m_state == 5) {
                for (i = 0; i < 3; i++) {
                    WidgetList *o = PageGroupList(v, i, 0);

                    if (o) {
                        int j;

                        for (j = 0; j < o->m_count; j++) {
                            Widget *e = o->m_widgets[j];

                            if ((e->m_flags & 0xF) && e->m_action == 5) {
                                Cobjet *st = e->m_object;
                                CobjetText *w;

                                w = (e->m_object->m_flags & 1)
                                        ? ((Cobjet2dVFonts *)e->m_object)->m_text
                                        : ((CobjetVFonts *)e->m_object)->m_text;
                                if ((e->m_object->m_flags & 2) && (w->m_flags & 0x400000) &&
                                    ((WidgetText *)e)->m_which > 0) {
                                    found2 = 1;
                                }
                            }
                        }
                    }
                }
            }
            if ((g->m_depth != 1 || found2) && !(g->m_flags & 0x200)) {
                if (g->m_images[9]) {
                    func_80077BE4(g->m_images[9], 0x120, g->m_CC, g->m_D4);
                }
                if (!v->m_30_9) {
                    t = func_80086A38(D_800C8C0C, v->m_title);
                } else {
                    t = func_80086A38(D_800C8C0C, g->m_20);
                }
                if (t) {
                    func_80080F30(font, t, g->m_CC + 5, g->m_D4);
                }
            }
            if (g->m_C4) {
                u32 *q = (u32 *)gPacketNext;
                u32 *p;

                q[0] = 0x05000000;
                q[1] = 0x2A101010;
                q[2] = XY22(0, g->m_D4 - 7);
                q[3] = XY22(0x200, g->m_D4 - 7);
                q[4] = XY22(0, g->m_D4 + 7);
                do {
                    q[5] = XY22(0x200, g->m_D4 + 7);
                } while (0);
                ADD_PRIM22E(gOt + 1, gPacketNext);
                // The mode packet as chunk_44's HudFeedDraw writes it: the pointer copied from the
                // reloaded global, the add through it, its step in a do { } while (0)
                p = (u32 *)gPacketNext;
                p[6] = 0x01000000;
                p += 6;
                p[1] = 0xE1000240;
                gPacketNext = (u8 *)p;
                ADD_PRIM22E(gOt + 1, p);
                do {
                    p += 2;
                } while (0);
                gPacketNext = (u8 *)p;
            }
        }
    }
}

void func_8003EC6C(Scene *g, int i, int v) {
    g->m_keys[i].m_04 = v;
}

void SceneSetKey(Scene *g, int i, int set, SceneKeyFn f) {
    switch (i) {
    case 0:
        g->m_keys[set].m_08 = (int)f;
        g->m_keys[set].m_44 = (int)f;
        g->m_keys[set].m_0C = (int)f;
        g->m_keys[set].m_48 = (int)f;
        g->m_keys[set].m_10 = (int)f;
        g->m_keys[set].m_4C = (int)f;
        g->m_keys[set].m_14 = (int)f;
        g->m_keys[set].m_50 = (int)f;
        g->m_keys[set].m_1C = (int)f;
        g->m_keys[set].m_58 = (int)f;
        g->m_keys[set].m_18 = (int)f;
        g->m_keys[set].m_54 = (int)f;
        g->m_keys[set].m_20 = (int)f;
        g->m_keys[set].m_5C = (int)f;
        g->m_keys[set].m_24 = (int)f;
        g->m_keys[set].m_60 = (int)f;
        g->m_keys[set].m_3C = (int)f;
        g->m_keys[set].m_78 = (int)f;
        g->m_keys[set].m_28 = (int)f;
        g->m_keys[set].m_64 = (int)f;
        g->m_keys[set].m_38 = (int)f;
        g->m_keys[set].m_74 = (int)f;
        g->m_keys[set].m_40 = (int)f;
        g->m_keys[set].m_94 = (int)f;
        break;
    case 21:
        g->m_keys[set].m_40 = (int)f;
        g->m_keys[set].m_94 = (int)f;
        break;
    case 1:
        g->m_keys[set].m_08 = (int)f;
        g->m_keys[set].m_44 = (int)f;
        break;
    case 2:
        g->m_keys[set].m_0C = (int)f;
        g->m_keys[set].m_48 = (int)f;
        break;
    case 3:
        g->m_keys[set].m_14 = (int)f;
        g->m_keys[set].m_50 = (int)f;
        break;
    case 4:
        g->m_keys[set].m_10 = (int)f;
        g->m_keys[set].m_4C = (int)f;
        break;
    case 5:
        g->m_keys[set].m_1C = (int)f;
        g->m_keys[set].m_58 = (int)f;
        break;
    case 6:
        g->m_keys[set].m_18 = (int)f;
        g->m_keys[set].m_54 = (int)f;
        break;
    case 7:
        g->m_keys[set].m_20 = (int)f;
        g->m_keys[set].m_5C = (int)f;
        break;
    case 8:
        g->m_keys[set].m_24 = (int)f;
        g->m_keys[set].m_60 = (int)f;
        break;
    case 10:
        g->m_keys[set].m_28 = (int)f;
        g->m_keys[set].m_64 = (int)f;
        break;
    case 11:
        g->m_keys[set].m_30 = (int)f;
        g->m_keys[set].m_6C = (int)f;
        break;
    case 12:
        g->m_keys[set].m_38 = (int)f;
        g->m_keys[set].m_74 = (int)f;
        break;
    case 9:
    case 13:
        g->m_keys[set].m_3C = (int)f;
        g->m_keys[set].m_78 = (int)f;
        break;
    }
}

int SceneGetKey(Scene *g, int kind, int set) {
    int r = 0;

    switch (kind) {
    case 1:
        r = g->m_keys[set].m_08;
        break;
    case 2:
        r = g->m_keys[set].m_0C;
        break;
    case 3:
        r = g->m_keys[set].m_14;
        break;
    case 4:
        r = g->m_keys[set].m_10;
        break;
    case 5:
        r = g->m_keys[set].m_1C;
        break;
    case 6:
        r = g->m_keys[set].m_18;
        break;
    case 7:
        r = g->m_keys[set].m_20;
        break;
    case 8:
        r = g->m_keys[set].m_24;
        break;
    case 10:
        r = g->m_keys[set].m_28;
        break;
    case 11:
        r = g->m_keys[set].m_30;
        break;
    case 12:
        r = g->m_keys[set].m_38;
        break;
    case 9:
    case 13:
        r = g->m_keys[set].m_3C;
        break;
    }
    return r;
}

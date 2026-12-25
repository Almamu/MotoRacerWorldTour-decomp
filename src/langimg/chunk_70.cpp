#include "common.h"
#include "langimg/ui.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/memcard.h"
#include "langimg/gamestate.h"
#include "langimg/scene.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"

/* The menus' pages' code, and the memory card pages' task
 * (docs/matching/issue-71-langimg-chunk70.md) */

extern "C" {

// The scene's own variables, at its m_A9C + 8 (the MOTOS page's view)
struct Sel70 {
    u8 m_00[8];
    int m_08;
    int m_0C;
    int m_10;
};
// And in its copy (m_AA4 + 8)
struct Sub70 {
    u8 m_00[8];
    int m_08;
};
// The MOTOS page's data (its ScenePage::m_data)
struct Num70 {
    u8 m_00[0x28];
    int *m_28;
};
struct Dig70 {
    u8 m_00[0x28];
    u8 *m_28;
};
struct Cell70 {
    u8 m_00[0x38];
    short *m_38;
};
struct Rect70 {
    short x, y, w, h;
};
struct Img70 {
    u8 m_00[0x18];
    Rect70 *m_18;
};
struct Pic70 {
    u8 m_00[0x20];
    Img70 *m_20;
    u8 m_24[0x58];
    Rect70 m_7C;
};
struct Page70 {
    int m_00;
    int m_04;
    int m_08;
    Num70 *m_0C;
    Num70 *m_10;
    Dig70 *m_14[6];
    Widget *m_2C;
    Pic70 *m_30;
    Cell70 *m_34[8];
    Cell70 *m_54[8];
    CobjetText *m_74;
    CobjetText *m_78[4];
    CardText *m_88;
    CardText *m_8C;
};

void __builtin_vec_delete(void *p);
void *__builtin_vec_new(int n);
int printf(const char *fmt, ...);
void func_8009CF14();
void func_800A6788(int a, int b);
int func_800AE9CC(void);
int func_80081318(int a, int b);
void func_80080F30(int a, char *b, int c, int d);
extern int D_800D5F0C;
extern int D_800D5FD4;
extern int D_800C89E8;
extern int D_800C89D0;
extern char D_800C94DC[];
extern char D_800C9BFC[];
extern int D_800C9C04;
extern SceneHook D_800C9750[];
extern SceneAction D_800C98F4[];
extern SceneNamed D_800C9A6C[];
extern SceneNamed D_800CBEA0[15];
extern int D_800CBE98;
extern int D_800C9C08, D_800C9C0C, D_800C9CEC, D_800C9BF8, D_800C9C18, D_800C8DCC, D_800C92C4;
extern char D_800C9B6C[], D_800C9B74[], D_800C9B7C[], D_800C9B84[], D_800C9B8C[];
extern char D_800C9B94[], D_800C9BA4[], D_800C9BB0[], D_800C9BB8[], D_800C9BC0[];
extern char D_800C9BC8[], D_800C9BD0[], D_800C9BDC[], D_800C9BE8[], D_800C9BF0[];
extern SceneHook D_800C9B30[];
extern SceneAction D_800C9B38[];
extern SceneNamed D_800C9B58[], D_800C9B64[];
extern char D_800C9C10[];
extern char D_800C9C1C[], D_800C9C2C[], D_800C9C3C[], D_800C9C48[], D_800C9C54[], D_800C9C60[];
extern char D_800C9C70[], D_800C9C84[], D_800C9C90[], D_800C9CA4[], D_800C9CB4[], D_800C9CC8[];
extern char D_800C94D0[];
extern char D_800C94D8[];

void func_8009D0E4(Scene *m);
void func_8009D1F8(void);
void func_8009D25C(Scene *m);
void func_8009D288(void);
void func_8009D2C8(Scene *m);
void func_8009D2D4(Scene *m);
void func_8009D410(void);
void func_8009D7A0(CardTask *o, int i);
int func_8009D830(CardTask *o);
void func_8009D9CC(CardTask *o);
void func_8009DDA8(Scene *m);
void func_8009DE0C(Scene *m);
void func_8009DF20(Scene *m);
void func_8009DF58(Scene *m);
void func_8009DF90(Scene *m);
void func_8009E164(CardTask *o);
void func_8009E1A0(CardTask *o);
void func_8009E24C(CardTask *o);
void func_8009E2E0(CardTask *o);
void func_8009E2FC(CardTask *o);
void func_8009E318(CardTask *o, int i);
void func_8009E3C0(CardTask *o, int x, int y, int w);
void func_8009E724(void);
int func_8009E72C(Scene *m, ScenePage *h);
void func_8009E930(Scene *m);
void func_8009E954(Scene *m);
void func_8009EAD0(Scene *m, int a);
}

void func_8009D0E4(Scene *m) {
    ScenePage *h = m->m_page;
    Widget *b;
    WidgetList *x;
    int r;

    if (stricmp(h->m_name, D_800C94D0)) {
        return;
    }
    b = PageFindWidget(h, D_800C94D8);
    x = PageGroupList(h, 1, 0);
    r = func_800AE9CC();
    if (r != 2) {
        ((WidgetWord *)b)->m_state = 0;
        ((WidgetWord *)b)->m_greyed = 1;
        if (x->m_focus == 2) {
            WidgetListFocusPrev(x, m);
        }
        ((CobjetVFonts *)b->m_object)->m_colour = b->m_grey;
    } else {
        ((WidgetWord *)b)->m_state = 1;
        ((WidgetWord *)b)->m_greyed = 0;
        if (x->m_focus != 2) {
            ((CobjetVFonts *)b->m_object)->m_colour = 0x7F7F7F;
        }
    }
}

void func_8009D1F8(void) {
    if (D_800D5FD4 & 2) {
        char *s = D_800C94DC;
        int h = func_80081318(D_800C89E8, 1);

        D_800C89D0 = 0x210;
        func_80080F30(h, s, 0x100, 0x100);
    }
}

void func_8009D25C(Scene *m) {
    SceneSetKey(m, 0x15, 0, (SceneKeyFn)func_8009CF14);
}

void func_8009D288(void) {
    int k;

    if (D_800D5F0C == 1 || D_800D5F0C == 4) {
        k = 0x13;
    } else {
        k = 0x12;
    }
    func_800A6788(k, 0);
}

void func_8009D2C8(Scene *m) {
    m->m_light = 0x85;
}

void func_8009D2D4(Scene *m) {
    m->m_light = 0x84;
}

void func_8009D2E0(void) {
    SceneBindings *t = (SceneBindings *)__builtin_new(0x20);

    t->m_hooks = D_800C9750;
    t->m_hookCount = 0x2C;
    t->m_actions = D_800C98F4;
    t->m_actionCount = 8;
    t->m_callbacks = D_800C9A6C;
    t->m_callbackCount = 0x17;
    t->m_data = D_800CBEA0;
    t->m_dataCount = 0xF;
    D_800C935C = t;
}

void func_8009D350(void) {
    SceneBindings *t = (SceneBindings *)__builtin_new(0x20);

    t->m_hooks = D_800C9B30;
    t->m_hookCount = 1;
    t->m_actions = D_800C9B38;
    t->m_actionCount = 2;
    t->m_callbacks = D_800C9B58;
    t->m_callbackCount = 1;
    t->m_data = D_800C9B64;
    t->m_dataCount = 1;
    D_800C9360 = t;
}

void func_8009D3B8(void) {
    if (D_800C935C) {
        __builtin_delete(D_800C935C);
        D_800C935C = 0;
    }
}

void func_8009D3E4(void) {
    if (D_800C9360) {
        __builtin_delete(D_800C9360);
        D_800C9360 = 0;
    }
}

/* The settings' names and values, made by their first user. */
// One entry: cleared, set, copied in
#define ENTRY70(i, name, v) \
    memset(&e, 0, sizeof(e)); \
    e.m_name = name; \
    e.m_value = (void *)v; \
    d[i] = e

// The table through a pointer taken inside the if: with D_800CBEA0[i] the
// address's low half came before the second memset and took its delay slot
void func_8009D410(void) {
    SceneNamed e;

    if (++D_800CBE98 == 1) {
        SceneNamed *d = D_800CBEA0;

        ENTRY70(0, D_800C9B6C, D_800C9C08);
        ENTRY70(1, D_800C9B74, D_800C9C0C);
        ENTRY70(2, D_800C9B7C, D_800C9CEC);
        ENTRY70(3, D_800C9B84, D_800C9BF8);
        ENTRY70(4, D_800C9B8C, D_800C9C18);
        ENTRY70(5, D_800C9B94, D_800C8DCC);
        ENTRY70(6, D_800C9BA4, D_800C92C4);
        ENTRY70(7, D_800C9BB0, D_800C92C4);
        ENTRY70(8, D_800C9BB8, D_800C92C4);
        ENTRY70(9, D_800C9BC0, D_800C9BF8);
        ENTRY70(10, D_800C9BC8, D_800C9CEC);
        ENTRY70(11, D_800C9BD0, D_800C9CEC);
        ENTRY70(12, D_800C9BDC, D_800C9CEC);
        ENTRY70(13, D_800C9BE8, D_800C9CEC);
        ENTRY70(14, D_800C9BF0, D_800C9CEC);
    }
}

void func_8009D7A0(CardTask *o, int i) {
    o->m_5C->m_model = o->m_texts[i].m_text;
}

void func_8009D7BC(CardTask *o) {
    CardInit();
    CardSetGameOnly(1);
    func_8009E0E8(o);
    func_8009D7A0(o, 0);
    o->m_running = 1;
}

void func_8009D804(CardTask *o) {
    CardQuit();
    func_8009E0AC(o);
}

/* The demo's playback, each frame. */
int func_8009D830(CardTask *o) {
    if (o->m_running) {
        o->m_result = CardUpdate(0, &o->m_progress);
        switch (o->m_state) {
        case 0:
            break;
        case 1:
            if (++o->m_timer > 800) {
                o->m_done = 0;
                o->m_running = 0;
                func_8009E0E8(o);
            }
            if (CardState(0) == 0x12 && !o->m_failed) {
                CardRequestLoad(0, o->m_name, o->m_buffer, o->m_size);
                func_8009E0E8(o);
                o->m_state = 2;
                func_8009D7A0(o, 5);
                func_8009E2E0(o);
            }
            break;
        case 2:
            o->m_timer++;
            func_8009E2FC(o);
            if (o->m_timer > 800) {
                o->m_done = 0;
                o->m_running = 0;
            }
            if (CardState(0) == 0x12 && o->m_result == 1) {
                o->m_done = 1;
                o->m_running = 0;
            }
            break;
        }
        switch (o->m_result) {
        case 2:
        case 4:
        case 7:
        case 11:
        case 14:
        case 15:
        case 17:
            o->m_done = 0;
            o->m_running = 0;
            o->m_failed = 1;
            break;
        }
    }
    return 0;
}

/* The memory card load task, each frame: its state (m_00) stepped by the
 * card's last result (m_08). */
void func_8009D9CC(CardTask *o) {
    o->m_result = CardUpdate(0, &o->m_progress);
    switch (o->m_state) {
    case 0:
        break;
    case 1:
        if (CardState(0) == 0x12) {
            if ((u32)o->m_result >= 2 && o->m_result != 0x12) {
                o->m_state = 0;
            } else {
                func_8009E318(o, 9);
                func_8009E1A0(o);
                o->m_state = 4;
            }
        }
        break;
    case 4:
        if (*o->m_answer == 1) {
            func_8009E318(o, 5);
            CardRequestLoad(0, o->m_name, o->m_buffer, o->m_size);
            o->m_state = 2;
            func_8009E24C(o);
            o->m_scene->m_flags |= 0x200;
        } else if (*o->m_answer == 2) {
            o->m_state = 0;
            func_8009E24C(o);
            SceneBack(o->m_scene, 1);
        }
        break;
    case 2:
        if (CardState(0) == 0x12 && o->m_result == 1) {
            o->m_state = 19;
            o->m_timer = 0;
        }
        break;
    case 19:
        if (o->m_timer < 100) {
            o->m_timer++;
            func_8009E24C(o);
            func_8009E318(o, 6);
        } else {
            SceneBack(o->m_scene, 1);
            o->m_done = 1;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 17:
        func_8009E24C(o);
        func_8009E318(o, 7);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    }
    switch (o->m_result) {
    case 4:
    case 7:
    case 11:
    case 17:
        if (o->m_state == 2) {
            if (o->m_retries >= 6) {
                o->m_state = 17;
                CardCancel(0);
                o->m_timer++;
                func_8009E24C(o);
                func_8009E318(o, 7);
                o->m_scene->m_flags &= ~0x200;
            } else {
                CardRequestLoad(0, o->m_name, o->m_buffer, o->m_size);
                o->m_retries++;
            }
        } else {
            func_8009E24C(o);
            func_8009E318(o, 2);
            o->m_state = 0;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 14:
        func_8009E24C(o);
        func_8009E318(o, 3);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 15:
        func_8009E24C(o);
        func_8009E318(o, 4);
        o->m_state = 12;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 2:
        if (o->m_state == 2) {
            if (o->m_timer < 100) {
                o->m_timer++;
                func_8009E24C(o);
                func_8009E318(o, 8);
            } else {
                SceneBack(o->m_scene, 1);
            }
        } else {
            CardCancel(0);
            o->m_state = 15;
            func_8009E24C(o);
            func_8009E318(o, 1);
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 3:
        if (o->m_state != 12) {
            func_8009E0E8(o);
        }
        break;
    }
}

void func_8009DDA8(Scene *m) {
    CardTask *o = (CardTask *)m->m_page->m_data;

    CardInit();
    CardSetGameOnly(1);
    func_8009E01C(o, D_800C9BFC, 0, gGameStatePtr, 0x15AC);
    func_8009E0E8(o);
}

void func_8009DE0C(Scene *m) {
    ScenePage *h;
    CardTask *o;
    GameSettings *d;
    Display *g;

    if (m->m_state == 1 || m->m_state == 4) {
        h = m->m_prev;
    } else {
        h = m->m_page;
    }
    o = (CardTask *)h->m_data;
    m->m_flags &= ~0x200;
    d = (GameSettings *)m->m_A98;
    if (o->m_done) {
        memcpy(gGameStatePtr, func_8009E0A0(o), 0x15AC);
        SceneSetState(m, (int *)&func_8009E0A0(o)->m_settings, 0x154, -1, 1, 1);
        m->m_light = 0x84;
        g = gDisplay;
        g->m_x = func_8009E0A0(o)->m_settings.m_screenX;
        g->m_y = func_8009E0A0(o)->m_settings.m_screenY;
        DisplayApplySettings(g);
        SoundSettingsApply(&d->m_sound);
    }
    d->m_114[8] = 3;
    func_8009E0AC(o);
    CardQuit();
}

void func_8009DF20(Scene *m) {
    if (m->m_page->m_data) {
        func_8009D9CC((CardTask *)m->m_page->m_data);
    }
}

void func_8009DF58(Scene *m) {
    if (m->m_page->m_data) {
        func_8009E360((CardTask *)m->m_page->m_data);
    }
}

void func_8009DF90(Scene *m) {
    CardTask *o = (CardTask *)m->m_page->m_data;

    if (o && m->m_page != o->m_after) {
        func_8009D830(o);
        if (!o->m_running && !D_800C9C04) {
            SceneSetPage(m, o->m_after, 0);
            D_800C9C04 = 1;
        }
    }
}

void *func_8009E01C(CardTask *o, char *a, int b, void *c, int n) {
    void *r;

    o->m_name = a;
    o->m_buffer = (u8 *)__builtin_vec_new(0x1FF0);
    memset(o->m_buffer, 0, 0x1FF0);
    r = memcpy(o->m_buffer + 0x400, c, n + 0x400);
    o->m_title = b;
    o->m_size = 0x1FF0;
    return r;
}

GameState *func_8009E0A0(CardTask *o) {
    return (GameState *)(o->m_buffer + 0x400);
}

void func_8009E0AC(CardTask *o) {
    if (o->m_buffer) {
        __builtin_vec_delete(o->m_buffer);
        o->m_buffer = 0;
    }
}

void func_8009E0E8(CardTask *o) {
    o->m_retries = 0;
    o->m_result = 0;
    o->m_progress = 0;
    o->m_timer = 0;
    o->m_done = 0;
    o->m_failed = 0;
    *o->m_answer = 0;
    o->m_state = 1;
    CardRequestCheck(0);
    func_8009E24C(o);
    func_8009E164(o);
    func_8009E2FC(o);
    o->m_message->m_model = o->m_texts[0].m_text;
}

void func_8009E164(CardTask *o) {
    *o->m_30 &= 0xFFF0FFFF;
    SceneSetButtonImage(o->m_scene);
}

void func_8009E1A0(CardTask *o) {
    o->m_buttons[0]->m_object->m_04 |= 2;
    o->m_buttons[1]->m_object->m_04 |= 2;
    *(int *)o->m_buttons[0] = (*(int *)o->m_buttons[0] & 0xFFF0FFFF) | 0x10000;
    *(int *)o->m_buttons[1] = (*(int *)o->m_buttons[1] & 0xFFF0FFFF) | 0x10000;
    SceneSetButtonImage(o->m_scene);
    *o->m_answer = 0;
}

void func_8009E24C(CardTask *o) {
    o->m_buttons[0]->m_object->m_04 &= ~2;
    o->m_buttons[1]->m_object->m_04 &= ~2;
    *(int *)o->m_buttons[0] &= 0xFFF0FFFF;
    *(int *)o->m_buttons[1] &= 0xFFF0FFFF;
    SceneSetButtonImage(o->m_scene);
}

void func_8009E2E0(CardTask *o) {
    o->m_box->m_04 &= ~2;
}

void func_8009E2FC(CardTask *o) {
    o->m_box->m_04 |= 2;
}

void func_8009E318(CardTask *o, int i) {
    func_8009E2FC(o);
    o->m_message->m_model = o->m_texts[i].m_text;
}

void func_8009E360(CardTask *o) {
    func_8009E3C0(o, 0x29, 0xBE, o->m_progress * 430 / 1000);
}

// A draw mode packet: its tag and the mode word
static inline u_long *DrawMode70(u_long *p) {
    p[0] = 0x01000000;
    p[1] = 0xE1000220;
    return p;
}

#ifdef NON_MATCHING
// Registers around the packets (147 off, 103 aligned; from 160 and 145 with tools/sweep.py passes: two
// splits, ot = gOt; ot += 1;, four do { } while (0)s and a draw mode set after ot; the last link's depth through a variable
// set to 1, as the original's slt with 1 in a register): each draw mode packet is set just past its
// primitive and the pointer stepped to it in place (`move`, `sw 0x1C`, `addiu 0x1C`, `sw 4`; see "GPU
// packets" in the techniques); here GCC gives the stepped pointer its own register, the next packet
// being built from it
/* A gauge: its frame, a tick, and the fill up to w (of 0x1AE). */
void func_8009E3C0(CardTask *o, int x, int y, int w) {
    Display *g = gDisplay;
    u_long *p;
    u_long *ot;

    ((void (*)(void *, int))g->m_vt[14].m_func)((char *)g + g->m_vt[14].m_delta, 0);
    p = (u_long *)gPacketNext;
    p[0] = 0x06000000;
    p[6] = 0x55555555;
    p[1] = 0x4E808000;
    p[2] = XY(x, y - 7);
    p[3] = XY(x + 0x1AE, y - 7);
    p[4] = XY(x + 0x1AE, y + 5);
    p[5] = XY(x, y + 5);
    ADD_PRIM(gOt + 1, gPacketNext);
    p = DrawMode70((u_long *)gPacketNext + 7);
    ot = gOt;
    ot += 1;
    gPacketNext = (u8 *)p;
    ADD_PRIM(ot, gPacketNext);
    gPacketNext += 8;
    p = (u_long *)gPacketNext;
    p[0] = 0x03000000;
    p[1] = 0x42008000;
    p[2] = XY(x, y - 7);
    p[3] = XY(x, y + 5);
    ADD_PRIM(gOt + 1, gPacketNext);
    p = DrawMode70((u_long *)gPacketNext + 4);
    ot = gOt;
    ot += 1;
    gPacketNext = (u8 *)p;
    ADD_PRIM(ot, gPacketNext);
    gPacketNext += 8;
    if (w < 0x1AE) {
        p = (u_long *)gPacketNext;
        p[0] = 0x05000000;
        p[1] = 0x2A000040;
        p[2] = XY(x, y - 7);
        p[3] = XY(x + w, y - 7);
        p[4] = XY(x, y + 5);
        p[5] = XY(x + w, y + 5);
        ADD_PRIM(gOt + 1, gPacketNext);
        ot = gOt + 1;
        p = DrawMode70((u_long *)gPacketNext + 6);
        gPacketNext = (u8 *)p;
        ADD_PRIM(ot, gPacketNext);
    } else {
        p = (u_long *)gPacketNext;
        p[0] = 0x05000000;
        p[1] = 0x2A002000;
        do {
            p[2] = XY(x, y - 7);
        } while (0);
        p[3] = XY(x + w, y - 7);
        p[4] = XY(x, y + 5);
        p[5] = XY(x + w, y + 5);
        ADD_PRIM(gOt + 1, gPacketNext);
        do {
            p = DrawMode70((u_long *)gPacketNext + 6);
        } while (0);
        do {
            ot = gOt + 1;
        } while (0);
        gPacketNext = (u8 *)p;
        ADD_PRIM(ot, gPacketNext);
    }
    gPacketNext += 8;
    p = (u_long *)gPacketNext;
    p[0] = 0x01000000;
    p[1] = 0xE1000220;
    {
        int z = 1;
        int n = gOtBuffer->m_len;

        if (z >= n) {
            z = n - 1;
        }
        ADD_PRIM(gOt + z, gPacketNext);
    }
    do {
        gPacketNext += 8;
    } while (0);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_70", func_8009E3C0);
#endif

void func_8009E724(void) {
}

/* The selected entry's four digits shown; returns its index. */
int func_8009E72C(Scene *m, ScenePage *h) {
    GameSettings *d;
    Sel70 *q;
    Page70 *p;
    int k;
    int j;
    int r;
    Dig70 **e;

    if (strnicmp(h->m_name, D_800C9C10, 5)) {
        return -1;
    }
    d = (GameSettings *)m->m_A98;
    q = (Sel70 *)(m->m_A9C + 8);
    p = (Page70 *)h->m_data;
    k = d->m_14[d->m_08];
    j = p->m_0C->m_28[k];
    r = WidgetSelected(p->m_2C);
    q->m_0C = r;
    q->m_10 = p->m_10->m_28[k];
    e = p->m_14;
    e += q->m_10 * (d->m_28[d->m_08][j] + 1);
    p->m_78[0]->m_letters[0] = (*e)->m_28[r * 4] + '0';
    p->m_78[0]->m_letters[1] = 0;
    p->m_78[1]->m_letters[0] = (*e)->m_28[r * 4 + 0x20] + '0';
    p->m_78[1]->m_letters[1] = 0;
    p->m_78[2]->m_letters[0] = (*e)->m_28[r * 4 + 0x40] + '0';
    p->m_78[2]->m_letters[1] = 0;
    p->m_78[3]->m_letters[0] = (*e)->m_28[r * 4 + 0x60] + '0';
    p->m_78[3]->m_letters[1] = 0;
    return j + d->m_28[d->m_08][j] * 2;
}

void func_8009E930(Scene *m) {
    func_8009E72C(m, m->m_page);
}

// The two do { } while (0) weigh their values as in a loop (GCC 2's reference
// counts; tools/sweep.py finds): the image's read puts the page in $s0 and the
// result in $s1, the second y's read gives d and its field $a2 and $a3 (as
// plain statements, in any order, 2 off or more). In the loop, one cell
// pointer for both rows (a, set again for the second) gives the original's
// $v1 for both and the index $a0; through p->m_34[i]->m_38 directly they took
// $a2/$a1/$a0.
void func_8009E954(Scene *m) {
    GameSettings *d = (GameSettings *)m->m_A98;
    Sel70 *q = (Sel70 *)(m->m_A9C + 8);
    ScenePage *h = m->m_page;
    Page70 *p = (Page70 *)h->m_data;
    int y = d->m_D0[0];
    int r;
    int i;
    CobjetText *l;
    u16 v;
    Rect70 rc;
    Pic70 *pic;
    Img70 *img;
    Rect70 *pr;

    if (d->m_08 == 1) {
        if (q->m_08 == d->m_08) {
            l = p->m_74;
            v = p->m_00;
        } else {
            l = p->m_74;
            v = p->m_04;
            do {
                y = d->m_D0[1];
            } while (0);
        }
    } else {
        l = p->m_74;
        v = p->m_08;
    }
    l->m_model = v;
    r = func_8009E72C(m, h);
    if (r < 0) {
        return;
    }
    WidgetSetSelected(p->m_2C, y);
    pic = p->m_30;
    do {
        img = pic->m_20;
    } while (0);
    pr = &rc;
    pr->x = 0;
    pr->y = y << 9;
    pr->w = 0;
    *img->m_18 = rc;
    rc.y--;
    pic->m_7C = rc;
    for (i = 0; i < 8; i++) {
        Cell70 *a = p->m_34[i];

        *a->m_38 = p->m_88[r].m_text;
        a = p->m_54[i];
        *a->m_38 = p->m_8C[r * 8 + i].m_text;
    }
}

void func_8009EAD0(Scene *m, int a) {
    Sub70 *p = (Sub70 *)((u8 *)m->m_AA4 + 8);

    if (!a) {
        p->m_08 = 1;
    }
}

/* The memory card task, each frame: its state (m_00) stepped by the card's
 * last result (m_08). */
void func_8009EAEC(CardTask *o) {
    o->m_result = CardUpdate(0, &o->m_progress);
    switch (o->m_state) {
    case 0:
        break;
    case 1:
        if (CardState(0) == 0x12) {
            if (o->m_result == 14) {
                if (CardFreeSpace(0) >= 0x2000) {
                    func_8009E318(o, 17);
                    func_8009E1A0(o);
                    o->m_state = 5;
                } else {
                    func_8009E318(o, 15);
                    o->m_state = 0;
                }
            } else {
                func_8009E318(o, 6);
                func_8009E1A0(o);
                o->m_state = 6;
            }
        }
        break;
    case 7:
        if (*o->m_answer == 1) {
            func_8009E318(o, 7);
            o->m_state = 9;
            func_8009E24C(o);
            o->m_scene->m_flags |= 0x200;
        } else if (*o->m_answer == 2) {
            o->m_state = 0;
            func_8009E24C(o);
            SceneBack(o->m_scene, 1);
        }
        break;
    case 6:
        if (*o->m_answer == 1) {
            CardErase(0, o->m_name);
        }
    case 5:
        if (*o->m_answer == 1) {
            func_8009E318(o, 11);
            CardRequestSave(0, o->m_name, (char *)o->m_title, o->m_buffer, o->m_size);
            o->m_state = 3;
            func_8009E24C(o);
            o->m_scene->m_flags |= 0x200;
        } else if (*o->m_answer == 2) {
            o->m_state = 0;
            func_8009E24C(o);
            SceneBack(o->m_scene, 1);
        }
        break;
    case 9:
        o->m_state = 10;
        break;
    case 10:
        o->m_state = 8;
        break;
    case 8:
        CardRequestFormat(0);
        o->m_state = 13;
        o->m_timer = 0;
        break;
    case 13:
        switch (o->m_result) {
        case 0:
            break;
        case 1:
            o->m_state = 21;
            break;
        }
        break;
    case 21:
        if (o->m_timer < 100) {
            o->m_timer++;
            func_8009E24C(o);
            func_8009E318(o, 8);
        } else {
            func_8009E318(o, 11);
            CardRequestSave(0, o->m_name, (char *)o->m_title, o->m_buffer, o->m_size);
            o->m_state = 3;
            func_8009E24C(o);
            o->m_timer = 0;
        }
        break;
    case 3:
        if (CardState(0) == 0x12 && o->m_result == 1) {
            o->m_state = 20;
            o->m_timer = 0;
        }
        break;
    case 20:
        if (o->m_timer < 100) {
            o->m_timer++;
            func_8009E24C(o);
            func_8009E318(o, 12);
        } else {
            SceneBack(o->m_scene, 1);
            o->m_done = 1;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 18:
        func_8009E318(o, 13);
        func_8009E24C(o);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    }
    switch (o->m_result) {
    case 9:
        printf(D_800C9C1C);
        func_8009E24C(o);
        func_8009E318(o, 13);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 16:
        printf(D_800C9C2C);
        func_8009E24C(o);
        func_8009E318(o, 9);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 7:
        if (o->m_result == 7) {
            printf(D_800C9C3C);
        }
    case 8:
        if (o->m_result == 8) {
            printf(D_800C9C48);
        }
    case 11:
        if (o->m_result == 11) {
            printf(D_800C9C54);
        }
    case 4:
        if (o->m_result == 4) {
            printf(D_800C9C60);
        }
        if (o->m_state == 13) {
            printf(D_800C9C70, o->m_timer);
            if (o->m_timer < 100) {
                o->m_timer++;
                func_8009E24C(o);
                func_8009E318(o, 9);
            } else {
                func_8009E0E8(o);
                o->m_timer = 0;
            }
        } else if (o->m_state == 3) {
            printf(D_800C9C84);
            if (o->m_retries >= 6) {
                o->m_state = 18;
                CardCancel(0);
                o->m_timer++;
                func_8009E24C(o);
                func_8009E318(o, 13);
                o->m_scene->m_flags &= ~0x200;
            } else {
                CardRequestSave(0, o->m_name, (char *)o->m_title, o->m_buffer, o->m_size);
                o->m_retries++;
            }
        } else {
            func_8009E24C(o);
            func_8009E318(o, 13);
            o->m_state = 0;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 15:
        printf(D_800C9C90);
        func_8009E1A0(o);
        func_8009E318(o, 5);
        o->m_state = 7;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 2:
        printf(D_800C9CA4, o->m_state);
        if ((u32)(o->m_state - 13) < 2) {
            printf(D_800C9CB4, o->m_timer);
            o->m_state = 14;
            if (o->m_timer < 100) {
                o->m_timer++;
                func_8009E24C(o);
                func_8009E318(o, 10);
            } else {
                func_8009E0E8(o);
                o->m_timer = 0;
            }
        } else if (o->m_state == 3) {
            printf(D_800C9CC8, 3);
            func_8009E24C(o);
            func_8009E318(o, 14);
            o->m_scene->m_flags &= ~0x200;
        } else {
            CardCancel(0);
            o->m_state = 15;
            func_8009E24C(o);
            func_8009E318(o, 1);
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 3:
        if (o->m_state != 7) {
            func_8009E0E8(o);
        }
        break;
    }
}

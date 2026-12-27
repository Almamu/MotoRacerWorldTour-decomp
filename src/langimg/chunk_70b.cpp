#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "langimg/ui.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/memcard.h"
#include "langimg/gamestate.h"
#include "langimg/scene.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"
#include "psyq.h"
#include "langimg/camera.h"
#include "langimg/archive.h"
#include "langimg/sdf.h"

/* The memory card's pages and their task, after the static initializer that ends the menus' file
 * (chunk_69): the old chunk_70's tail (docs/matching/issue-71-langimg-chunk70.md), then the
 * old chunk_71's head, to func_800A0248. One file with chunk_71 (docs/source_files.md): each
 * card page's step is followed by its handlers, and the save page's run across the old 8 KB
 * cut (CardSaveUpdate, then MenuSaveOpen). The old chunk_71's functions are the file's end, to
 * DbLoad: one object, built with the game's flags. */

extern "C" {

// The menu's own variables, at the scene's m_varBuf + 8 (the MOTOS page's view)
struct Sel70 {
    u8 m_00[8];
    int m_08;
    int m_0C;
    int m_10;
};
// And in its copy (m_varSaved + 8)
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
void *__builtin_vec_new(unsigned int n);
int printf(const char *fmt, ...);
extern char D_800C9BFC[];
extern int D_800C9C04;
extern int D_800C9C08, D_800C9C0C, D_800C9CEC, D_800C9BF8, D_800C9C18, D_800C8DCC, D_800C92C4;
extern char D_800C9C10[];
extern char D_800C9C1C[], D_800C9C2C[], D_800C9C3C[], D_800C9C48[], D_800C9C54[], D_800C9C60[];
extern char D_800C9C70[], D_800C9C84[], D_800C9C90[], D_800C9CA4[], D_800C9CB4[], D_800C9CC8[];

void CardStartupText(CardTask *o, int i);
int CardStartupUpdate(CardTask *o);
void CardLoadUpdate(CardTask *o);
void MenuLoadOpen(Scene *m);
void MenuLoadClose(Scene *m);
void MenuLoadHandle(Scene *m);
void MenuLoadDraw(Scene *m);
void MenuLectureHandle(Scene *m);
void func_8009E164(CardTask *o);
void CardTaskShowButtons(CardTask *o);
void CardTaskHideButtons(CardTask *o);
void CardTaskHideBox(CardTask *o);
void CardTaskShowBox(CardTask *o);
void CardTaskMessage(CardTask *o, int i);
void CardDrawGauge(CardTask *o, int x, int y, int w);
void MenuMotosDraw(void);
int MotosUpdate(Scene *m, ScenePage *h);
void MenuMotosHandle(Scene *m);
void MenuMotosOpen(Scene *m);
void MenuMotosClose(Scene *m, int a);
}

void CardStartupText(CardTask *o, int i) {
    o->m_5C->m_model = o->m_texts[i].m_text;
}

void CardStartupBegin(CardTask *o) {
    CardInit();
    CardSetGameOnly(1);
    CardTaskReset(o);
    CardStartupText(o, 0);
    o->m_running = 1;
}

void CardStartupEnd(CardTask *o) {
    CardQuit();
    CardTaskFree(o);
}

/* The demo's playback, each frame. */
int CardStartupUpdate(CardTask *o) {
    if (o->m_running) {
        o->m_result = CardUpdate(0, &o->m_progress);
        switch (o->m_state) {
        case 0:
            break;
        case 1:
            if (++o->m_timer > 800) {
                o->m_done = 0;
                o->m_running = 0;
                CardTaskReset(o);
            }
            if (CardState(0) == 0x12 && !o->m_failed) {
                CardRequestLoad(0, o->m_name, o->m_buffer, o->m_size);
                CardTaskReset(o);
                o->m_state = 2;
                CardStartupText(o, 5);
                CardTaskHideBox(o);
            }
            break;
        case 2:
            o->m_timer++;
            CardTaskShowBox(o);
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
void CardLoadUpdate(CardTask *o) {
    o->m_result = CardUpdate(0, &o->m_progress);
    switch (o->m_state) {
    case 0:
        break;
    case 1:
        if (CardState(0) == 0x12) {
            if ((u32)o->m_result >= 2 && o->m_result != 0x12) {
                o->m_state = 0;
            } else {
                CardTaskMessage(o, 9);
                CardTaskShowButtons(o);
                o->m_state = 4;
            }
        }
        break;
    case 4:
        if (*o->m_answer == 1) {
            CardTaskMessage(o, 5);
            CardRequestLoad(0, o->m_name, o->m_buffer, o->m_size);
            o->m_state = 2;
            CardTaskHideButtons(o);
            o->m_scene->m_flags |= 0x200;
        } else if (*o->m_answer == 2) {
            o->m_state = 0;
            CardTaskHideButtons(o);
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
            CardTaskHideButtons(o);
            CardTaskMessage(o, 6);
        } else {
            SceneBack(o->m_scene, 1);
            o->m_done = 1;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 17:
        CardTaskHideButtons(o);
        CardTaskMessage(o, 7);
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
                CardTaskHideButtons(o);
                CardTaskMessage(o, 7);
                o->m_scene->m_flags &= ~0x200;
            } else {
                CardRequestLoad(0, o->m_name, o->m_buffer, o->m_size);
                o->m_retries++;
            }
        } else {
            CardTaskHideButtons(o);
            CardTaskMessage(o, 2);
            o->m_state = 0;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 14:
        CardTaskHideButtons(o);
        CardTaskMessage(o, 3);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 15:
        CardTaskHideButtons(o);
        CardTaskMessage(o, 4);
        o->m_state = 12;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 2:
        if (o->m_state == 2) {
            if (o->m_timer < 100) {
                o->m_timer++;
                CardTaskHideButtons(o);
                CardTaskMessage(o, 8);
            } else {
                SceneBack(o->m_scene, 1);
            }
        } else {
            CardCancel(0);
            o->m_state = 15;
            CardTaskHideButtons(o);
            CardTaskMessage(o, 1);
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 3:
        if (o->m_state != 12) {
            CardTaskReset(o);
        }
        break;
    }
}

void MenuLoadOpen(Scene *m) {
    CardTask *o = (CardTask *)m->m_page->m_data;

    CardInit();
    CardSetGameOnly(1);
    CardTaskInit(o, D_800C9BFC, 0, gGameStatePtr, 0x15AC);
    CardTaskReset(o);
}

void MenuLoadClose(Scene *m) {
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
    d = (GameSettings *)m->m_shared;
    if (o->m_done) {
        memcpy(gGameStatePtr, CardTaskData(o), 0x15AC);
        SceneSetState(m, (int *)&CardTaskData(o)->m_settings, 0x154, -1, 1, 1);
        m->m_light = 0x84;
        g = gDisplay;
        g->m_x = CardTaskData(o)->m_settings.m_screenX;
        g->m_y = CardTaskData(o)->m_settings.m_screenY;
        DisplayApplySettings(g);
        SoundSettingsApply(&d->m_sound);
    }
    d->m_114[8] = 3;
    CardTaskFree(o);
    CardQuit();
}

void MenuLoadHandle(Scene *m) {
    if (m->m_page->m_data) {
        CardLoadUpdate((CardTask *)m->m_page->m_data);
    }
}

void MenuLoadDraw(Scene *m) {
    if (m->m_page->m_data) {
        CardTaskDrawGauge((CardTask *)m->m_page->m_data);
    }
}

void MenuLectureHandle(Scene *m) {
    CardTask *o = (CardTask *)m->m_page->m_data;

    if (o && m->m_page != o->m_after) {
        CardStartupUpdate(o);
        if (!o->m_running && !D_800C9C04) {
            SceneSetPage(m, o->m_after, 0);
            D_800C9C04 = 1;
        }
    }
}

void *CardTaskInit(CardTask *o, char *a, int b, void *c, int n) {
    void *r;

    o->m_name = a;
    o->m_buffer = (u8 *)__builtin_vec_new(0x1FF0);
    memset(o->m_buffer, 0, 0x1FF0);
    r = memcpy(o->m_buffer + 0x400, c, n + 0x400);
    o->m_title = b;
    o->m_size = 0x1FF0;
    return r;
}

GameState *CardTaskData(CardTask *o) {
    return (GameState *)(o->m_buffer + 0x400);
}

void CardTaskFree(CardTask *o) {
    if (o->m_buffer) {
        __builtin_vec_delete(o->m_buffer);
        o->m_buffer = 0;
    }
}

void CardTaskReset(CardTask *o) {
    o->m_retries = 0;
    o->m_result = 0;
    o->m_progress = 0;
    o->m_timer = 0;
    o->m_done = 0;
    o->m_failed = 0;
    *o->m_answer = 0;
    o->m_state = 1;
    CardRequestCheck(0);
    CardTaskHideButtons(o);
    func_8009E164(o);
    CardTaskShowBox(o);
    o->m_message->m_model = o->m_texts[0].m_text;
}

void func_8009E164(CardTask *o) {
    *o->m_30 &= 0xFFF0FFFF;
    SceneSetButtonImage(o->m_scene);
}

void CardTaskShowButtons(CardTask *o) {
    o->m_buttons[0]->m_object->m_flags |= 2;
    o->m_buttons[1]->m_object->m_flags |= 2;
    *(int *)o->m_buttons[0] = (*(int *)o->m_buttons[0] & 0xFFF0FFFF) | 0x10000;
    *(int *)o->m_buttons[1] = (*(int *)o->m_buttons[1] & 0xFFF0FFFF) | 0x10000;
    SceneSetButtonImage(o->m_scene);
    *o->m_answer = 0;
}

void CardTaskHideButtons(CardTask *o) {
    o->m_buttons[0]->m_object->m_flags &= ~2;
    o->m_buttons[1]->m_object->m_flags &= ~2;
    *(int *)o->m_buttons[0] &= 0xFFF0FFFF;
    *(int *)o->m_buttons[1] &= 0xFFF0FFFF;
    SceneSetButtonImage(o->m_scene);
}

void CardTaskHideBox(CardTask *o) {
    o->m_box->m_flags &= ~2;
}

void CardTaskShowBox(CardTask *o) {
    o->m_box->m_flags |= 2;
}

void CardTaskMessage(CardTask *o, int i) {
    CardTaskShowBox(o);
    o->m_message->m_model = o->m_texts[i].m_text;
}

void CardTaskDrawGauge(CardTask *o) {
    CardDrawGauge(o, 0x29, 0xBE, o->m_progress * 430 / 1000);
}

// A draw mode packet: its tag and the mode word

// Each draw mode is set just past its primitive through d, a copy of the reloaded packet pointer
// stepped in place, and the next packet's pointer is stepped from a copy r of d (addu $a1, $v1,
// $zero; addiu $v1, $a1, 8): func_8009AA2C's pattern, d pinned to $v1, r a plain local behind
// OPAQUE (so it isn't folded into d), the step behind OPAQUE (see "A copy and a step from it" in
// the techniques); the second step goes into q ($a0), the bar's pointer, and each arm's draw mode
// is copied into j ($v0) for the step at the join (as chunk_57's func_80084E1C). The next tag is
// stored through a plain pointer (*t) so the line's link reads gPacketNext again; the last draw
// mode reads it through a volatile lvalue (the original loads it again right after the store),
// and the DELAY_SLOT_BARRIER keeps its constant after that store; its link as ADD_PRIM_E and the
// last step without a do-while put the epilogue's restores before the step, as the original's.
// Nothing may be pinned to $a1: the call's 0 argument into $a1 must stay raised in sched1.
/* A gauge: its frame, a tick, and the fill up to w (of 0x1AE). */
void CardDrawGauge(CardTask *o, int x, int y, int w) {
    Display *g = gDisplay;
    u_long *p;

    {
        // The method pinned to $v0: q and j set $a0 and $v0 more than once, so neither the this
        // adjustment into $a0 nor the method's load is raised in sched1, and the load (priority 3)
        // goes above the adjustment (4). The display is then live over the load and takes $t0.
        register void (*f)(void *, int) asm("$2") = (void (*)(void *, int))g->m_vt[14].m_func;

        f((char *)g + g->m_vt[14].m_delta, 0);
    }
    {
        // The first packet in a block-local pointer: local alloc gives it $a0 before x's low half
        // (p, which lives on to the tail, was a global left with $a1).
        u_long *s = (u_long *)gPacketNext;

        s[0] = 0x06000000;
        s[6] = 0x55555555;
        s[1] = 0x4E808000;
        s[2] = XY(x, y - 7);
        s[3] = XY(x + 0x1AE, y - 7);
        s[4] = XY(x + 0x1AE, y + 5);
        s[5] = XY(x, y + 5);
    }
    ADD_PRIM(gOt + 1, gPacketNext);
    // The do-while's loop note makes the insn after it a barrier in both schedulers. On this
    // empty asm rather than on d's load, 0xE1000220's lui/ori can go above d's copy; it clobbers
    // $v1 (d's, set next), so the link's temporaries still skip $v1 as with d's load there.
    CLOBBER_REG("$3");
    {
        register u_long *d asm("$3");
        u_long *r;
        u_long m; // the line's mode word

        d = (u_long *)gPacketNext;
        d[7] = 0x01000000;
        d += 7;
        d[1] = 0xE1000220;
        {
            u_long *ot = gOt + 1;

            gPacketNext = (u8 *)d;
            ADD_PRIM_E(ot, gPacketNext);
        }
        // The original has lui m, r's copy, ori m. m's halves split by an OPAQUE give the ori a
        // luid of its own between r's copy and the step; r set twice (two OPAQUEs) isn't raised in
        // sched1, so it stays in source order. m's life starts next to the link and r's two insns
        // later, so the link's temporaries skip $a0/$a1 for the original's $a3/$a2; m's three
        // OPAQUEs give it the higher priority, so it takes $a0 before r.
        m = 0x42000000;
        OPAQUE(m);
        r = d;
        OPAQUE(r);
        OPAQUE(r);
        OPAQUE(m);
        OPAQUE(m);
        m |= 0x8000;
        d = r + 2;
        OPAQUE(d);
        gPacketNext = (u8 *)d;
        {
            u_long *t = r + 2;

            *t = 0x03000000;
        }
        d[1] = m;
        d[2] = XY(x, y - 7);
        d[3] = XY(x, y + 5);
        ADD_PRIM(gOt + 1, gPacketNext);
    }
    {
        register u_long *d asm("$3");
        u_long *r;
        register u_long *q asm("$4");
        register u_long *j asm("$2");

        d = (u_long *)gPacketNext;
        d[4] = 0x01000000;
        d += 4;
        d[1] = 0xE1000220;
        {
            u_long *ot = gOt + 1;

            gPacketNext = (u8 *)d;
            ADD_PRIM(ot, gPacketNext);
        }
        r = d;
        OPAQUE(r);
        q = r + 2;
        OPAQUE(q);
        gPacketNext = (u8 *)q;
        if (w < 0x1AE) {
            {
                u_long *t = r + 2;

                *t = 0x05000000;
            }
            q[1] = 0x2A000040;
            q[2] = XY(x, y - 7);
            q[3] = XY(x + w, y - 7);
            q[4] = XY(x, y + 5);
            q[5] = XY(x + w, y + 5);
            ADD_PRIM(gOt + 1, gPacketNext);
            q = (u_long *)gPacketNext;
            q[6] = 0x01000000;
            q += 6;
            q[1] = 0xE1000220;
            {
                u_long *ot = gOt + 1;

                gPacketNext = (u8 *)q;
                ADD_PRIM(ot, gPacketNext);
            }
            j = q;
        } else {
            {
                u_long *t = r + 2;

                *t = 0x05000000;
            }
            q[1] = 0x2A002000;
            q[2] = XY(x, y - 7);
            q[3] = XY(x + w, y - 7);
            q[4] = XY(x, y + 5);
            q[5] = XY(x + w, y + 5);
            ADD_PRIM(gOt + 1, gPacketNext);
            q = (u_long *)gPacketNext;
            q[6] = 0x01000000;
            q += 6;
            q[1] = 0xE1000220;
            {
                u_long *ot = gOt + 1;

                gPacketNext = (u8 *)q;
                ADD_PRIM(ot, gPacketNext);
            }
            j = q;
        }
        gPacketNext = (u8 *)(j + 2);
    }
    DELAY_SLOT_BARRIER();
    p = *(u_long *volatile *)&gPacketNext;
    p[0] = 0x01000000;
    p[1] = 0xE1000220;
    {
        int z = 1;
        int n = gOtBuffer->m_len;

        if (z >= n) {
            z = n - 1;
        }
        ADD_PRIM_E(gOt + z, gPacketNext);
    }
    gPacketNext += 8;
}

void MenuMotosDraw(void) {
}

/* The selected entry's four digits shown; returns its index. */
int MotosUpdate(Scene *m, ScenePage *h) {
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
    d = (GameSettings *)m->m_shared;
    q = (Sel70 *)(m->m_varBuf + 8);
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

void MenuMotosHandle(Scene *m) {
    MotosUpdate(m, m->m_page);
}

// The two do { } while (0) weigh their values as in a loop (GCC 2's reference
// counts; tools/sweep.py finds): the image's read puts the page in $s0 and the
// result in $s1, the second y's read gives d and its field $a2 and $a3 (as
// plain statements, in any order, 2 off or more). In the loop, one cell
// pointer for both rows (a, set again for the second) gives the original's
// $v1 for both and the index $a0; through p->m_34[i]->m_38 directly they took
// $a2/$a1/$a0.
void MenuMotosOpen(Scene *m) {
    GameSettings *d = (GameSettings *)m->m_shared;
    Sel70 *q = (Sel70 *)(m->m_varBuf + 8);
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
    r = MotosUpdate(m, h);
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

void MenuMotosClose(Scene *m, int a) {
    Sub70 *p = (Sub70 *)((u8 *)m->m_varSaved + 8);

    if (!a) {
        p->m_08 = 1;
    }
}

/* The memory card task, each frame: its state (m_00) stepped by the card's
 * last result (m_08). */
void CardSaveUpdate(CardTask *o) {
    o->m_result = CardUpdate(0, &o->m_progress);
    switch (o->m_state) {
    case 0:
        break;
    case 1:
        if (CardState(0) == 0x12) {
            if (o->m_result == 14) {
                if (CardFreeSpace(0) >= 0x2000) {
                    CardTaskMessage(o, 17);
                    CardTaskShowButtons(o);
                    o->m_state = 5;
                } else {
                    CardTaskMessage(o, 15);
                    o->m_state = 0;
                }
            } else {
                CardTaskMessage(o, 6);
                CardTaskShowButtons(o);
                o->m_state = 6;
            }
        }
        break;
    case 7:
        if (*o->m_answer == 1) {
            CardTaskMessage(o, 7);
            o->m_state = 9;
            CardTaskHideButtons(o);
            o->m_scene->m_flags |= 0x200;
        } else if (*o->m_answer == 2) {
            o->m_state = 0;
            CardTaskHideButtons(o);
            SceneBack(o->m_scene, 1);
        }
        break;
    case 6:
        if (*o->m_answer == 1) {
            CardErase(0, o->m_name);
        }
    case 5:
        if (*o->m_answer == 1) {
            CardTaskMessage(o, 11);
            CardRequestSave(0, o->m_name, (char *)o->m_title, o->m_buffer, o->m_size);
            o->m_state = 3;
            CardTaskHideButtons(o);
            o->m_scene->m_flags |= 0x200;
        } else if (*o->m_answer == 2) {
            o->m_state = 0;
            CardTaskHideButtons(o);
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
            CardTaskHideButtons(o);
            CardTaskMessage(o, 8);
        } else {
            CardTaskMessage(o, 11);
            CardRequestSave(0, o->m_name, (char *)o->m_title, o->m_buffer, o->m_size);
            o->m_state = 3;
            CardTaskHideButtons(o);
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
            CardTaskHideButtons(o);
            CardTaskMessage(o, 12);
        } else {
            SceneBack(o->m_scene, 1);
            o->m_done = 1;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 18:
        CardTaskMessage(o, 13);
        CardTaskHideButtons(o);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    }
    switch (o->m_result) {
    case 9:
        printf(D_800C9C1C);
        CardTaskHideButtons(o);
        CardTaskMessage(o, 13);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 16:
        printf(D_800C9C2C);
        CardTaskHideButtons(o);
        CardTaskMessage(o, 9);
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
                CardTaskHideButtons(o);
                CardTaskMessage(o, 9);
            } else {
                CardTaskReset(o);
                o->m_timer = 0;
            }
        } else if (o->m_state == 3) {
            printf(D_800C9C84);
            if (o->m_retries >= 6) {
                o->m_state = 18;
                CardCancel(0);
                o->m_timer++;
                CardTaskHideButtons(o);
                CardTaskMessage(o, 13);
                o->m_scene->m_flags &= ~0x200;
            } else {
                CardRequestSave(0, o->m_name, (char *)o->m_title, o->m_buffer, o->m_size);
                o->m_retries++;
            }
        } else {
            CardTaskHideButtons(o);
            CardTaskMessage(o, 13);
            o->m_state = 0;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 15:
        printf(D_800C9C90);
        CardTaskShowButtons(o);
        CardTaskMessage(o, 5);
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
                CardTaskHideButtons(o);
                CardTaskMessage(o, 10);
            } else {
                CardTaskReset(o);
                o->m_timer = 0;
            }
        } else if (o->m_state == 3) {
            printf(D_800C9CC8, 3);
            CardTaskHideButtons(o);
            CardTaskMessage(o, 14);
            o->m_scene->m_flags &= ~0x200;
        } else {
            CardCancel(0);
            o->m_state = 15;
            CardTaskHideButtons(o);
            CardTaskMessage(o, 1);
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 3:
        if (o->m_state != 7) {
            CardTaskReset(o);
        }
        break;
    }
}

/* The rest of the file's .data (0x800C9BF8): the card pages' words (chunk_27
 * reads them too) with the card file's name and the bikes' page prefix, and
 * the card task's messages, all declared above. */
int D_800C9BF8 = 0;
char D_800C9BFC[] = "MRWT";
int D_800C9C04 = 0;
int D_800C9C08 = 0;
int D_800C9C0C = 0;
char D_800C9C10[] = "MOTOS";
int D_800C9C18 = 0;
char D_800C9C1C[] = "MCE_SAVEERROR\n";
char D_800C9C2C[] = "MCE_FORMATERR\n";
char D_800C9C3C[] = "MCE_OPEN\n";
char D_800C9C48[] = "MCE_CREATE\n";
char D_800C9C54[] = "MCE_CLOSE\n";
char D_800C9C60[] = "MCE_FAILURE\n";
char D_800C9C70[] = "CARDWFORMAT F (%d)\n";
char D_800C9C84[] = "CARDSAVE\n";
char D_800C9C90[] = "MCE_NOTFORMATED\n";
char D_800C9CA4[] = "MCE_NOCARD(%d)\n";
char D_800C9CB4[] = "CARDWFORMAT (%d)\n";
char D_800C9CC8[] = "MCE_CARDWS(%d)\n";

/* The old chunk_71's head, from MenuSaveOpen (the save page, whose step CardSaveUpdate is
 * above) to func_800A0248: the screen position, the sound options and preview, the world pages
 * and the records; the file goes on in chunk_71 (docs/matching/issue-72-langimg-chunk71.md). */
extern "C" {

// The WORLD pages' data (and the SR pages', the DRAGSTER, TRIAL and TRAFFIC
// pages'): images drawn in pairs of frames
struct Spr71 {
    int m_a[18]; // 0x00
    int m_c[18]; // 0x48
    int m_b[18]; // 0x90
    int m_d[18]; // 0xD8
    u8 m_120[0xC];
    int m_12C, m_130, m_134, m_138;
    int m_13C; // the frame drawn
    int m_140; // the frame to draw
};

// A track (chunk_69's)
struct Trk71 {
    u8 m_00[0x18];
    int m_18;
};
struct Lvl71 {
    int m_00; // how many tracks
    Trk71 *m_04;
};

extern int gSndPreview;
extern s8 gSndPreviewOn;
extern s8 gSndPreviewMaster;
extern short gSndPreviewVolume;
extern int D_800CBF1C; // after it in this file's .sbss; nothing reads it
void SfxStop(int id);
void SndPreviewUpdate(void);

void MenuSaveHandle(Scene *m);
void MenuSaveDraw(Scene *m);
void MenuActionSndMasterCb(Scene *s, int why, Widget *w);
void MenuActionSndCb(Scene *s, int why, Widget *w);
void SndPreviewStop(void);
void MenuSoundHandle(Scene *m);
void MenuSoundClose(Scene *m, int b);
void MenuOptionHandle(Scene *m);
char *func_800A006C(char *p);
extern char D_800C9CD8[];
int func_800AFB98(int a);

void MenuSaveOpen(Scene *m);
void MenuSaveClose(Scene *m);
void ScreenPosKeyLeft(int *key, int x, ScenePlayer *p);
void ScreenPosKeyRight(int *key, int x, ScenePlayer *p);
void ScreenPosKeyUp(int *key, int x, ScenePlayer *p);
void ScreenPosKeyDown(int *key, int x, ScenePlayer *p);
void MenuScreenPosClose(Scene *m, int b);
int func_800A0078(char *d, char *s);

int func_80087468(void *a, int b, int c, int d, int e, int f);
extern char *gDbFileName;
extern char gDbFileNameFormat[];
struct Sig71 {
    int m_00; // 0x12345670
    u8 m_04;
};
extern Sig71 *D_800BC888;
extern u8 D_800C9D40;

void MenuDragsterOpen(Scene *m);
void MenuTrialOpen(Scene *m);
void MenuTrafficOpen(Scene *m);
void MenuScreenPosStart(Scene *m);
char *DbFileName(void);
void MenuWorldDisp(Scene *m);
extern int
    gGameSoundSmall asm("gGameSound"); // gGameState's m_settings.m_sound, declared small (one la)
extern int
    gGameSettingsSmall asm("gGameSettings"); // gGameState's m_settings, declared small (one la)
extern int D_800C9EDC, D_800C9EE0, D_800C9EE4, D_800C9EEC, D_800C9EF0, D_800C9EF4, D_800C9EF8,
    D_800C9EFC;
extern int D_800C6710;
extern Lvl71 *D_800C6710_ asm("D_800C6710");   // also read here as a pointer
extern Lvl71 *D_800C6710a[] asm("D_800C6710"); // and as an array (loaded split)
extern int *D_800C9EF0_ asm("D_800C9EF0");     // also read here as a pointer
extern int D_800C8DC0, D_800D5FC8, D_800D5F6C, D_800CBF20;
extern void *gHud;
extern u8 gHudTexts[], gModuleRunner[];
void *__builtin_new(unsigned int n);
void SfxInit(void);
void CobjetAnglesClear(void);
void *HudListInit(void *p);
void HudListAlloc(void *c, int n);
void HudTextPoolAlloc(void *t, int n, short m);
int ModuleRunnerPost(void *a, int b, int c, int d, ...);
int func_8009FE70(void);

void MenuSrDisp(Scene *m);
void MenuOptionClose(Scene *m, int b);
int DbLoad(void);
// A frame counter in the low 30 bits
struct Clock71 {
    int m_t : 30;
};
extern Clock71 gTimerNow;
extern int gSndPreviewStopTime;
extern int gSndWorld[];
void SfxSetVolume(int a, int b);
int SfxPlay(int id, int a);
void func_80014368(int *a, int h, int b);
// A named list's entry (its 32-byte names)
struct Item32 {
    u8 m_00[32];
};
extern char D_800C9D1C[], D_800C9D28[];
extern char D_800C9CF0[], D_800C9CF8[], D_800C9D00[], D_800C9D08[], D_800C9D14[];
void MenuWorldEndDraw(Scene *m);

void SndPreviewUpdate(void);
void MenuWorldOpen(Scene *m);
}

void MenuSaveOpen(Scene *m) {
    CardTask *s = (CardTask *)m->m_page->m_data;

    CardInit();
    CardSetGameOnly(1);
    SceneSaveState(m);
    CardTaskInit(s, D_800C9CD8, 0, gGameStatePtr, 0x15AC);
    CardTaskReset(s);
}

/* A menu's sound stopped. The sprite is read before the flag's store (the
 * original keeps the menu in $a1, the sound in $a0 for the call). */
void MenuSaveClose(Scene *m) {
    ScenePage *s;

    if (m->m_state == 1 || m->m_state == 4) {
        s = m->m_prev;
    } else {
        s = m->m_page;
    }
    {
        CardTask *p = (CardTask *)s->m_data;

        m->m_flags &= ~0x200;
        CardTaskFree(p);
    }
    CardQuit();
}

void MenuSaveHandle(Scene *m) {
    if (m->m_page->m_data) {
        CardSaveUpdate((CardTask *)m->m_page->m_data);
    }
}

void MenuSaveDraw(Scene *m) {
    if (m->m_page->m_data) {
        CardTaskDrawGauge((CardTask *)m->m_page->m_data);
    }
}

void ScreenPosKeyLeft(int *key, int x, ScenePlayer *c) {
    Scene *m = c->m_scene;
    int code = *key;
    Display *g = gDisplay;
    GameSettings *o = (GameSettings *)m->m_shared;

    if (code == 0xFE) {
        if (--o->m_screenX < -10) {
            o->m_screenX = -10;
        }
        g->m_x = o->m_screenX;
        DisplayApplySettings(g);
    }
}

void ScreenPosKeyRight(int *key, int x, ScenePlayer *c) {
    Scene *m = c->m_scene;
    int code = *key;
    Display *g = gDisplay;
    GameSettings *o = (GameSettings *)m->m_shared;

    if (code == 0xFE) {
        if (++o->m_screenX > 20) {
            o->m_screenX = 20;
        }
        g->m_x = o->m_screenX;
        DisplayApplySettings(g);
    }
}

void ScreenPosKeyUp(int *key, int x, ScenePlayer *c) {
    Scene *m = c->m_scene;
    int code = *key;
    Display *g = gDisplay;
    GameSettings *o = (GameSettings *)m->m_shared;

    if (code == 0xFE) {
        if (--o->m_screenY < 0) {
            o->m_screenY = 0;
        }
        g->m_y = o->m_screenY;
        DisplayApplySettings(g);
    }
}

void ScreenPosKeyDown(int *key, int x, ScenePlayer *c) {
    Scene *m = c->m_scene;
    int code = *key;
    Display *g = gDisplay;
    GameSettings *o = (GameSettings *)m->m_shared;

    if (code == 0xFE) {
        if (++o->m_screenY > 40) {
            o->m_screenY = 40;
        }
        g->m_y = o->m_screenY;
        DisplayApplySettings(g);
    }
}

/* The sound options' keys. */
void MenuScreenPosStart(Scene *m) {
    SceneSetKey(m, 1, 0, ScreenPosKeyUp);
    SceneSetKey(m, 2, 0, ScreenPosKeyDown);
    SceneSetKey(m, 4, 0, ScreenPosKeyLeft);
    SceneSetKey(m, 3, 0, ScreenPosKeyRight);
    m->m_image = 1;
    func_800AFB98(1);
    m->m_light = 0x85;
}

void MenuScreenPosClose(Scene *m, int b) {
    Display *g;
    GameSettings *o;

    m->m_light = 0x84;
    g = gDisplay;
    if (!b) {
        o = (GameSettings *)((u8 *)m->m_varSaved + m->m_localWords * 4 + 8);
    } else {
        o = (GameSettings *)m->m_shared;
    }
    g->m_x = o->m_screenX;
    g->m_y = o->m_screenY;
    DisplayApplySettings(g);
    func_800AFB98(2);
}

void MenuActionSndMasterCb(Scene *s, int why, Widget *w) {
    gSndPreviewMaster = 1;
    MenuActionSndCb(s, why, w);
}

void MenuActionSndCb(Scene *s, int why, Widget *w) {
    gSndPreviewVolume = *(u16 *)((WidgetStepper *)w)->m_var;
    if (why == 3) {
        gSndPreviewOn = 1;
    }
}

/* The menu's music: started, at the options' volume, or stopped. */
void SndPreviewUpdate(void) {
    int t = gTimerNow.m_t;

    if (gSndPreviewOn) {
        if ((u32)(t - gSndPreviewStopTime) > 100) {
            int vol = 0x3F;
            int h;

            if (!gSndPreviewMaster) {
                vol = gSndPreviewVolume * 63 / 100;
            }
            SfxSetVolume(4, vol);
            h = gSndPreview;
            if (h == -1) {
                h = gSndPreview = SfxPlay(10, 0x7F);
            }
            func_80014368(gSndWorld, h, 0x7F);
        }
    } else {
        SfxStop(gSndPreview);
        gSndPreview = -1;
        gSndPreviewStopTime = t;
    }
    gSndPreviewOn = 0;
    gSndPreviewMaster = 0;
}

void SndPreviewStop(void) {
    gSndPreviewMaster = 0;
    gSndPreviewOn = 0;
    SfxStop(gSndPreview);
    gSndPreview = -1;
}

void MenuSoundHandle(Scene *m) {
    SoundSettingsApply(&((GameSettings *)m->m_shared)->m_sound);
    SndPreviewUpdate();
}

void MenuSoundClose(Scene *m, int b) {
    u8 *p;

    if (!b) {
        p = (u8 *)m->m_varSaved + m->m_localWords * 4 + 8;
    } else {
        p = (u8 *)m->m_shared;
    }
    SoundSettingsApply((SoundSettings *)(p + 0xE0));
    SndPreviewStop();
}

void MenuOptionHandle(Scene *m) {
    SoundSettingsApply((SoundSettings *)(m->m_varBuf + 0x40));
    SndPreviewUpdate();
}

// The address passed is set in both branches: the two sets are merged into
// one la after the join (cross-jumping, after combine), so the 0xE0 stays an
// addiu of its own in the call's delay slot, as the original's. Set once
// after the if, GCC folds the offset into the la. The copies' address is one
// la in each branch through the small alias gGameSoundSmall.
/* Seven words saved, or restored. */
void MenuOptionClose(Scene *m, int b) {
    u8 *p = m->m_varBuf;
    u8 *q;

    if (!b) {
        *(SoundSettings *)(p + 0x40) = *(SoundSettings *)&gGameSoundSmall;
        q = (u8 *)&gGameSettingsSmall;
    } else {
        *(SoundSettings *)&gGameSoundSmall = *(SoundSettings *)(p + 0x40);
        q = (u8 *)&gGameSettingsSmall;
    }
    SoundSettingsApply((SoundSettings *)(q + 0xE0));
    SndPreviewStop();
}

// A point on the screen
struct Pt71 {
    short x;
    short y;
};

/* The pointer on the card screen: the line from the selected slot's object
 * to the cursor's, and the cursor's colour by whether the slot is used. */
// The link is ADD_PRIM_E: as ADD_PRIM (a do { } while (0)), the link word and
// the shifted pointer took $a0 and $v1 where the original has $a1 and $a0.
void MenuWorldEndDraw(Scene *m) {
    ScenePage *n;

    if (m->m_state == 1 || m->m_state == 4) {
        n = m->m_prev;
    } else {
        n = m->m_page;
    }
    if (!strnicmp(n->m_name, D_800C9CF0, 5)) {
        Spr71 *s = (Spr71 *)n->m_data;
        Cobjet *from = CobjetListFind(n->m_objects, D_800C9CF8, 6);
        Cobjet *to = CobjetListFind(n->m_objects, D_800C9D00, 4);
        SceneList *r = PageFindList(n, D_800C9D08);
        Cobjet *cur = CobjetListFind(n->m_objects, D_800C9D14, 6);
        WidgetList *k = PageGroupList(n, 1, 0);
        Cobjet *at;
        Pt71 pt[2];
        u_long *p;
        u_long *ot;

        if (s) {
            s->m_140 = k->m_focus;
        }
        at = k->m_widgets[k->m_focus]->m_object;
        ((CobjetVFonts *)to)->m_text->m_model = ((CobjetVFonts *)at)->m_text->m_model;
        if (((int *)r->m_data)[k->m_focus]) {
            PageSetSprite(n, cur, 0x442FD9B);
        } else {
            PageSetSprite(n, cur, 0x2F6FAE58);
        }
        {
            Pt71 *pa = &pt[0];
            Pt71 *pb;

            CobjetScreenPosition(&gCamera->m_view, from, (long *)pa);
            pb = &pt[1];
            CobjetScreenPosition(&gCamera->m_view, at, (long *)pb);
            p = (u_long *)gPacketNext;
            p[0] = 0x06000000;
            p[6] = 0x55555555;
            p[1] = 0x4CFFFFFF;
            p[2] = ((pt[1].x - 2) & 0xFFFF) | ((pb->y - 1) << 16);
            p[3] = ((pb->y - 1) << 16) | 0x118;
            p[4] = (pa->y << 16) | 0x118;
            p[5] = ((pt[0].x + 12) & 0xFFFF) | (pa->y << 16);
        }
        ADD_PRIM_E(gOt + 1, gPacketNext);
        gPacketNext += 0x1C;
    }
}

/* The sprite's frame drawn, if it changed. */
void MenuWorldDisp(Scene *m) {
    ScenePage *n;
    Spr71 *s;

    if (m->m_state == 1 || m->m_state == 4) {
        n = m->m_prev;
    } else {
        n = m->m_page;
    }
    s = (Spr71 *)n->m_data;
    if (s) {
        int i = s->m_140;

        if (i != s->m_13C) {
            func_80087468(s->m_120, s->m_a[i], 0, s->m_12C, s->m_130, s->m_b[i]);
            s->m_13C = i;
        }
    }
}

/* The sprite's frame drawn from its second half, if it changed. */
void MenuSrDisp(Scene *m) {
    ScenePage *n;
    Spr71 *s;

    if (m->m_state == 1 || m->m_state == 4) {
        n = m->m_prev;
    } else {
        n = m->m_page;
    }
    s = (Spr71 *)n->m_data;
    if (s) {
        int i = s->m_140;

        if (i != s->m_13C) {
            func_80087468(s->m_120, s->m_c[i], 0, s->m_12C, s->m_130, s->m_d[i]);
            s->m_13C = i;
        }
    }
}

void MenuWorldOpen(Scene *m) {
    ScenePage *n = m->m_page;
    GameSettings *o = (GameSettings *)m->m_shared;
    Spr71 *s = (Spr71 *)n->m_data;
    SceneList *r;
    PageEvent *y;
    int k;

    PageFindList(n, D_800C9D1C);
    s->m_13C = -1;
    if (!o->m_08) {
        k = o->m_114[12];
        r = PageFindList(n, D_800C9D1C);
    } else {
        k = o->m_114[13];
        r = PageFindList(n, D_800C9D28);
    }
    if (k) {
        y = PageFindEventSeq(n, (char *)&((Item32 *)r->m_data)[k - 1]);
        SeqStart(y->m_seq, 1, 0, -1);
    } else {
        y = PageFindEventSeq(n, (char *)r->m_data);
        SeqStart(y->m_seq, 1, 1, -1);
    }
}

void MenuDragsterOpen(Scene *m) {
    Spr71 *s = (Spr71 *)m->m_page->m_data;

    DrawSync(0);
    func_80087468(s->m_120, s->m_c[17], 1, s->m_12C, s->m_130, s->m_d[17]);
    func_80087468(s->m_120, s->m_c[16], 1, s->m_134, s->m_138, s->m_d[16]);
}

void MenuTrialOpen(Scene *m) {
    Spr71 *s = (Spr71 *)m->m_page->m_data;

    DrawSync(0);
    func_80087468(s->m_120, s->m_c[12], 1, s->m_12C, s->m_130, s->m_d[12]);
    func_80087468(s->m_120, s->m_c[11], 1, s->m_134, s->m_138, s->m_d[11]);
}

void MenuTrafficOpen(Scene *m) {
    Spr71 *s = (Spr71 *)m->m_page->m_data;

    DrawSync(0);
    func_80087468(s->m_120, s->m_c[15], 1, s->m_12C, s->m_130, s->m_d[15]);
    func_80087468(s->m_120, s->m_c[14], 1, s->m_134, s->m_138, s->m_d[14]);
}

/* The game's state set up once: counters, the cards, the tracks' laps. */
// gDisplayTable and gGameState are declared small (gGameStateSmall), so their addresses are one la
// at each use, as the original's. The counter's result is held in a local and
// stored after the two flags (0 first): stored straight from the call, the last
// call's stack arguments came out in other registers and order.
int func_8009FE70(void) {
    int r;

    SfxInit();
    CobjetAnglesClear();
    D_800C8DC0 = 0;
    gHud = HudListInit(__builtin_new(0xC));
    HudListAlloc(gHud, 0x40);
    HudTextPoolAlloc(gHudTexts, 0x10, 0x400);
    r = DbLoad();
    GameStateSetFlagPtrs((GameState *)&gGameStateSmall);
    if (r) {
        if (D_800C6710_->m_00 == 0x12) {
            int i;

            for (i = 0; i < 0x12; i++) {
                D_800C9EF0_[i] = D_800C6710_->m_04[i].m_18;
            }
        }
        int t = DisplayTableFind(&gDisplayTable, DisplayTableGet(&gDisplayTable, 0));
        D_800D5F6C = 0;
        D_800D5FC8 = -1;
        D_800CBF20 = t;
        r = ModuleRunnerPost(gModuleRunner, 2, -1, 2, 0x11, 2, &D_800CBF20, 7) != 0;
    }
    return r;
}

/* A data file's name (Data\DB_D_n.sdf), made by its first user. */
char *DbFileName(void) {
    if (!gDbFileName) {
        int v;

        gDbFileName = (char *)__builtin_vec_new(16);
        strncpy(gDbFileName, gDbFileNameFormat, 16);
        gDbFileName[15] = 0;
        gDbFileName[8] = 'D';
        if (D_800BC888 && D_800BC888->m_00 == 0x12345670) {
            v = D_800BC888->m_04;
        } else {
            v = D_800C9D40;
        }
        gDbFileName[10] = v + '0';
    }
    return gDbFileName;
}

char *func_800A006C(char *p) {
    *p = 0;
    return p;
}

/* A name of up to three characters copied. */
int func_800A0078(char *d, char *s) {
    int r = 0;

    if (s && *(s8 *)s) {
        if (strlen(s) < 4) {
            strncpy(d, s, 4);
            d[3] = 0;
            r = 1;
        }
    }
    return r;
}

Record *RecordInit(Record *e) {
    func_800A006C(e->m_name);
    RecordClear(e);
    return e;
}

void RecordClear(Record *e) {
    e->m_value = -1;
    e->m_0A = -1;
    e->m_08 = -1;
    e->m_name[0] = 0;
}

void func_800A013C(Record *e) {
    e->m_08 = -1;
}

RecordTable *RecordTableInit(RecordTable *g) {
    int i;
    Record *e = g->m_best;

    for (i = 4; i != -1; i--) {
        RecordInit(e);
        e++;
    }
    RecordInit(&g->m_one);
    g->m_lowFirst = 1;
    RecordTableClear(g);
    return g;
}

void RecordTableClearBest(RecordTable *g) {
    int i;

    for (i = 4; i >= 0; i--) {
        RecordClear(&g->m_best[i]);
    }
}

void RecordTableClearOne(RecordTable *g) {
    RecordClear(&g->m_one);
}

void RecordTableClear(RecordTable *g) {
    RecordTableClearBest(g);
    RecordTableClearOne(g);
}

void func_800A0248(RecordTable *g) {
    int i = 5;
    Record *e = g->m_best;

    for (; i != 0; i--) {
        func_800A013C(e);
        e++;
    }
    func_800A013C(&g->m_one);
}

/* The file's end (the old chunk_71): the records' insertions (RecordTableInsert,
 * RecordTableSetOne) and the data file (DbLoad), then the file's data and .sbss
 * (docs/matching/issue-72-langimg-chunk71.md) */

extern "C" {

extern short gSndPreviewVolume;
extern int D_800CBF1C; // after it in this file's .sbss; nothing reads it
extern int D_800CBF20;
extern char *gDbFileName;
char *DbFileName(void);
extern int D_800C9EDC, D_800C9EE0, D_800C9EE4, D_800C9EEC, D_800C9EF0, D_800C9EF4, D_800C9EF8,
    D_800C9EFC;
extern int D_800C6710;
// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss")
short gSndPreviewVolume;
int D_800CBF1C;
int D_800CBF20;

int DbLoad(void);
extern int gSndPreviewStopTime;
extern char D_800C9D1C[], D_800C9D28[];
extern char D_800C9CF0[], D_800C9CF8[], D_800C9D00[], D_800C9D08[], D_800C9D14[];
}

/* A value put in the group's table of five in its order, the entries after
 * it moved down one; 0 if it doesn't go in. */
// The two searches are the same shape, a first compare and a do-while (a while
// or a for is rotated, the counter's increment duplicated): the ascending one
// compares the value the -1 test read (x), the descending one reads its first
// entry again. Written with gotos, the ascending loop let CSE follow the jump
// into the descending one and reuse that value, which only
// -fno-cse-follow-jumps undid. The copy loop has its own `if (i < 4)`: with only the for's guard,
// j = 4 is set before the guard's branch and takes its delay slot, where the
// original has r = 1.
int RecordTableInsert(RecordTable *g, u32 a, char *name, int d, int e) {
    int r = 0;

    if (a != (u32)-1) {
        int i = 0;
        Record *p = g->m_best;
        int j;
        u32 x;

        if (~p->m_value) {
            if (g->m_lowFirst) {
                x = p->m_value;
                if (x < a) {
                    do {
                        p++;
                        if (++i >= 5) {
                            goto out;
                        }
                        x = p->m_value;
                    } while (~x && x < a);
                }
            } else {
                if (a < (u32)p->m_value) {
                    do {
                        p++;
                        if (++i >= 5) {
                            goto out;
                        }
                        x = p->m_value;
                    } while (~x && a < x);
                }
            }
        }
        if (i < 5) {
            r = 1;
            if (i < 4) {
                for (j = 4; i < j; j--) {
                    Record *q = &g->m_best[j];

                    q->m_value = q[-1].m_value;
                    *(int *)q->m_name = *(int *)q[-1].m_name;
                    q->m_08 = q[-1].m_08;
                    q->m_0A = q[-1].m_0A;
                }
            }
            g->m_best[i].m_0A = d;
            g->m_best[i].m_value = a;
            g->m_best[i].m_08 = e;
            *(int *)g->m_best[i].m_name = *(int *)name;
        }
    }
out:
    return r;
}

/* The last entry set, if it's empty or the value goes the group's way. */
int RecordTableSetOne(RecordTable *g, u32 a, char *name, int d, int e) {
    int r = 0;
    u32 t = g->m_one.m_value;

    if (t == (u32)-1 || (a < t && g->m_lowFirst) || (t < a && !g->m_lowFirst)) {
        g->m_one.m_value = a;
        g->m_one.m_0A = d;
        g->m_one.m_08 = e;
        *(int *)g->m_one.m_name = *(int *)name;
        r = 1;
    }
    return r;
}

/* The data file (Data\DB_D_n.sdf, DbFileName) loaded, its 11 roots to these globals. */
int DbLoad(void) {
    void *t[11];
    void **p = t;

    t[0] = &D_800C9EE0;
    t[1] = &D_800C9EE4;
    t[2] = gChampionships;
    t[3] = &D_800C9EEC;
    t[4] = &D_800C9EF0;
    t[5] = &D_800C9EF4;
    t[6] = &D_800C9EF8;
    t[7] = &D_800C9EFC;
    t[8] = &gKernTables;
    t[9] = &D_800C6710;
    t[10] = &D_800C9EDC;
    DbFileName();
    return SdfLoad(gDbFileName, p, 11, 0, 0, 0, 0) != 0;
}

/* This chunk's .data (0x800C9CD8), its two files': the sound preview's
 * part (the card file's name, the preview's state, a word chunk_27 and
 * chunk_70 read, its pages' names, then two words nothing reads), and from
 * 0x800C9D3C the game state's part (the file of the strings in .rodata):
 * words chunk_72, 26, 27, 71 and 05/27b/65 read (D_800C9D3D, chunk_26's, a
 * second name in the first), the game modes' table (nothing reads it), the
 * tracks' short names (chunk_28 and chunk_29 read the table), the game
 * state's words (gamestate.h) and the data file's name. All declared above
 * or second names. */
char D_800C9CD8[] = "MRWT";
int gSndPreview = -1;
int gSndPreviewStopTime = 0;
s8 gSndPreviewOn = 0;
s8 gSndPreviewMaster = 0;
int D_800C9CEC = 0;
char D_800C9CF0[] = "WORLD";
char D_800C9CF8[] = "f_blk2";
char D_800C9D00[] = "f_t0";
char D_800C9D08[] = "TabInt03";
char D_800C9D14[] = "f_MOTO";
char D_800C9D1C[] = "SelWorld";
char D_800C9D28[] = "SelWorld2";
int D_800C9D34[2] = {-1, 0};

u8 D_800C9D3C_def[4] __asm__("D_800C9D3C") = {0, 0, 0, 0};
__asm__(".globl D_800C9D3D");
SECOND_NAME("D_800C9D3D", "D_800C9D3C + 1");
int D_800C9D40_def[8] __asm__("D_800C9D40") = {0, -1, 0, -1, 0, -1, 0, -1};
int D_800C9D60[5] = {-1, -1, -1, -1, -1};
u8 D_800C9D74[12] = {0, 0, 0, 0, 0x30, 0x75, 0, 0, 0, 0, 0, 0};
char D_800C9D80[] = "FreeStyle";
char D_800C9D8C[] = "Traffic";
char D_800C9D94[] = "Trial";
char D_800C9D9C[] = "Dragster";
char D_800C9DA8[] = "QuickArcade";
char D_800C9DB4[] = "Training";
char D_800C9DC0[] = "TimeAttack";
char D_800C9DCC[] = "SingleRace";
char D_800C9DD8[] = "Championship";
char D_800C9DE8[] = "TrainingWithShadow";
struct GameMode71 {
    int m_id;
    char *m_name;
};
GameMode71 gGameModeNames[10] = {
    {0, D_800C9D80}, {1, D_800C9D8C}, {2, D_800C9D94}, {3, D_800C9D9C}, {4, D_800C9DA8},
    {5, D_800C9DB4}, {6, D_800C9DC0}, {7, D_800C9DCC}, {8, D_800C9DD8}, {9, D_800C9DE8},
};
char D_800C9E4C[] = "Sdf";
char D_800C9E50[] = "Suz";
char D_800C9E54[] = "Bar";
char D_800C9E58[] = "Chi";
char D_800C9E5C[] = "Rey";
char D_800C9E60[] = "Usa";
char D_800C9E64[] = "Sac";
char D_800C9E68[] = "Eas";
char D_800C9E6C[] = "IdM";
char D_800C9E70[] = "IM2";
char D_800C9E74[] = "IM3";
char D_800C9E78[] = "Tri";
char D_800C9E7C[] = "Tr2";
char D_800C9E80[] = "FSt";
char D_800C9E84[] = "Tfc";
char D_800C9E88[] = "Tf2";
char D_800C9E8C[] = "Dr1";
char D_800C9E90[] = "Dr2";
char *D_800C9E94[18] = {
    D_800C9E4C, D_800C9E50, D_800C9E54, D_800C9E58, D_800C9E5C, D_800C9E60,
    D_800C9E64, D_800C9E68, D_800C9E6C, D_800C9E70, D_800C9E74, D_800C9E78,
    D_800C9E7C, D_800C9E80, D_800C9E84, D_800C9E88, D_800C9E8C, D_800C9E90,
};
int D_800C9EDC = 0;
int D_800C9EE0 = 0;
int D_800C9EE4 = 0;
Championship *gChampionships_def[1] __asm__("gChampionships") = {0};
int D_800C9EEC = 0;
int D_800C9EF0 = 0;
int D_800C9EF4 = 0;
int D_800C9EF8 = 0;
int D_800C9EFC = 0;
char *gDbFileName = 0;
char gDbFileNameFormat[] = "Data\\DB_X_X.sdf";

#include "common.h"
#include "match.h"
#include "psyq.h"
#include "input.h"
#include "langimg/frame.h"
#include "langimg/display.h"
#include "langimg/camera.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/loading.h"
#include "langimg/gamestate.h"
#include "langimg/scene.h"
#include "langimg/menu.h"
#include "langimg/module.h"

/* main (which LIBSN's startup calls), the heap's sizes, and the menus' code after
 * it: the old chunk_68's tail (docs/matching/issue-69-langimg-chunk68.md) */

extern "C" {
// Something with a table of states at 0xF4
struct Laps68 {
    u8 m_00[0xC0];
    int m_C0;
};
struct Sub68 {
    u8 m_00[0x18F];
    u8 m_18F;
    u8 m_190[4];
    Laps68 *m_194;
};
struct Tab68 {
    u8 m_00[0x48];
    int *m_48;
    u8 m_4C[4];
    int m_50;
};
struct Obj68 {
    u8 m_00[0x50];
    int m_50;
};
// The configuration and curve pages' data (ScenePage::m_data, bound by name): one layout
// both read parts of (Hud68 and Grf68 are views of it as MenuConfigurationShow and
// MenuCurveDraw read it); m_E0 the players' pad types, m_F4 their vibration's frames left
struct PageData68 {
    u8 m_00[4];
    Sub68 *m_04;
    u8 m_08[0xA0];
    int m_A8;
    int m_AC;
    int m_B0;
    int m_B4;
    u8 m_B8[0x20];
    Obj68 *m_D8[2];
    int m_E0[2];
    u8 m_E8[0xC];
    int m_F4[9];
    u8 m_118[0x2048];
    Tab68 *m_2160;
};
struct Pair68 {
    u8 m_00[0x18];
    int m_18[2];
};
// The scene's script variables (Scene::m_varBuf): the page's words from 8 on; m_08.m_18 the
// players' buttons' layouts being chosen
struct Src68 {
    u8 m_00[8];
    Pair68 m_08;
};
// The same object as PageData68, as MenuConfigurationShow draws it: a player's HUD
struct Flag68 {
    u8 m_00[4];
    int m_04;
};
struct Val68 {
    u8 m_00[8];
    int m_08;
};
struct Lbl68 {
    u8 m_00[8];
    short m_08;
};
struct Txt68 {
    u8 m_00[0xC];
    char *m_0C;
};
struct Cnt68 {
    u8 m_00[0x48];
    int *m_48;
};
struct Flags68 {
    Flag68 *m_00;
    Flag68 *m_04;
};
struct Hud68 {
    int m_00[14];
    u8 m_38[0x18];
    int m_50;
    int m_54;
    int m_58;
    int m_5C;
    Val68 *m_60[20]; // ten per player
    Lbl68 *m_B0[2];
    Txt68 *m_B8[2];
    Flag68 *m_C0[2];
    Flags68 m_C8[2];
    Cnt68 *m_D8[2];
    int m_E0[2];
    int m_E8;
    int m_EC;
    int m_F0;
    int m_F4[2];
};
// Which of the HUD's values goes in each of its ten slots
struct Layout68 {
    u8 m_00[8];
    int m_08[14];
    u8 m_40[4];
    int m_44[20]; // m_44[17] and m_44[19] also flags
};

void MenuConfigurationShow(Hud68 *s, Scene *m);
// The layouts, read as a const array (MenuConfigurationShow: a load sched2 may move over the stores
// before it, the mechanism of #940)
extern Layout68 *const D_800C9290[1];

/* After chunk_67's data (0x800C8DBC; its file's or this one's), five words of
 * the game's: a seed chunk_36c sets (chunk_38 reads it), a word chunk_71
 * reads, the heap's sizes LIBSN's startup reads (_ramsize, 2 MB, and
 * _stacksize, 4 KB; chunk_28 prints the free memory with them) and a word
 * chunk_27 and chunk_70 read, then this file's layouts and their table. */
int D_800C8DBC = 0;
int D_800C8DC0 = 0;
int _ramsize = 0x200000;
int _stacksize = 0x1000;
int D_800C8DCC = 0;
// clang-format off
int D_800C8DD0[38] = {
    -1, -1, 1, 1, 0, 0, 6, 2,
    3, 5, 8, 9, 7, 4, -1, -1,
    -1, -1, -1, -1, -1, 8, 2, 3,
    7, 6, 9, 5, 4, -1, -1, 9,
    -1, 0, 1, -1, -1, -1,
};
int D_800C8E68[38] = {
    -1, -1, 1, 1, 0, 0, 8, 2,
    3, 7, 6, 9, 5, 4, -1, -1,
    -1, -1, -1, -1, -1, 6, -1, -1,
    5, 8, 9, 7, 4, -1, -1, -1,
    -1, 0, 1, -1, 2, -1,
};
int D_800C8F00[38] = {
    -1, -1, 1, 1, 0, 0, 6, 2,
    3, 5, 8, 4, 7, 9, -1, -1,
    -1, 1, 1, 0, 0, 6, -1, -1,
    5, 8, 9, 7, 4, -1, -1, -1,
    -1, -1, -1, -1, 2, -1,
};
int D_800C8F98[38] = {
    -1, -1, 1, 1, 0, 0, 6, 2,
    3, 5, 4, 9, 8, 7, -1, -1,
    -1, -1, -1, -1, -1, 6, -1, -1,
    5, 8, -1, 7, -1, -1, -1, 9,
    4, -1, 2, 0, 1, -1,
};
int D_800C9030[38] = {
    -1, -1, 1, 1, 0, 0, 5, 2,
    3, 4, 8, 9, 7, 6, -1, -1,
    -1, -1, -1, -1, -1, -1, 6, -1,
    -1, 8, 9, 7, 4, -1, -1, 5,
    4, 0, 1, -1, 2, -1,
};
int D_800C90C8[38] = {
    -1, -1, 1, 1, 0, 0, 3, 5,
    6, 2, 8, 9, 7, 4, -1, -1,
    -1, -1, -1, -1, -1, 8, -1, -1,
    7, 6, 9, 5, 4, -1, -1, -1,
    -1, -1, 2, 0, 1, -1,
};
int D_800C9160[38] = {
    -1, -1, 1, 1, 0, 0, 3, 8,
    7, 2, 6, 9, 5, 4, -1, -1,
    -1, -1, -1, -1, -1, 6, -1, -1,
    5, 8, 4, 7, 9, -1, -1, -1,
    -1, -1, 2, 0, 1, -1,
};
int D_800C91F8[38] = {
    -1, -1, 1, 1, 0, 0, 5, 2,
    3, 6, 9, 8, 4, 7, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 8, 4, 7, 9, -1, -1, 5,
    6, 0, 1, -1, 2, -1,
};
// clang-format on
int *D_800C9290_def[8] __asm__("D_800C9290") = {D_800C8DD0, D_800C8E68, D_800C8F00, D_800C8F98,
                                                D_800C9030, D_800C90C8, D_800C9160, D_800C91F8};

void MenuActionVib(Scene *m, int a, Widget *k);
void MenuConfigurationHandle(Scene *m);
void GameSetup(void);
// module.h's ModuleRunnerFrame, which main calls with a frame count too (in $a1, unused):
// the call sets it (docs/decomp.md, "Headers")
void ModuleRunnerFrame68(int *o, int frame) __asm__("ModuleRunnerFrame");
void MenuCurveClose(Scene *m, int b);
int MenuCurveEase(int a, int b, int c, int d, int e);
void MenuConfigurationSetImages(int *d);
void MenuConfigurationPadType(int *v, int a, ScenePlayer *k);
void MenuConfigurationStart(Scene *m);
void MenuConfigurationClose(Scene *m, int b);
void MenuCurveOpen(Scene *m);
}

/* The game's start: the libraries, the cards, then the main loop. GCC calls __main (the
 * constructor list) first by itself, as the boot executable's main. */
int main(void) {
    int i;

    i = 0;
    GameInit();
    GameSetup();
    func_800A1B4C();
    gDisplay = DisplayTableGetDisplay(&gDisplayTable, 0);
    for (;;) {
        ModuleRunnerFrame68(&gModuleRunnerS, i++);
    }
}

/* The configuration page's data (D_800C8DCC, chunk_27 sets it up): the pad buttons' 24 images,
 * from gVrmTable (MenuConfigurationShow puts them in the layout's slots). */
void MenuConfigurationSetImages(int *d) {
    d[2] = (int)gVrmTable[59];
    d[3] = (int)gVrmTable[59];
    d[0] = (int)gVrmTable[60];
    d[1] = (int)gVrmTable[60];
    d[4] = (int)gVrmTable[66];
    d[5] = (int)gVrmTable[65];
    d[6] = (int)gVrmTable[67];
    d[7] = (int)gVrmTable[68];
    d[10] = (int)gVrmTable[71];
    d[11] = (int)gVrmTable[72];
    d[8] = (int)gVrmTable[73];
    d[9] = (int)gVrmTable[74];
    d[12] = (int)gVrmTable[70];
    d[13] = (int)gVrmTable[69];
    d[14] = (int)gVrmTable[85];
    d[15] = (int)gVrmTable[86];
    d[16] = (int)gVrmTable[87];
    d[17] = (int)gVrmTable[88];
    d[18] = (int)gVrmTable[89];
    d[19] = (int)gVrmTable[90];
    d[20] = (int)gVrmTable[91];
    d[21] = (int)gVrmTable[92];
    d[22] = (int)gVrmTable[93];
    d[23] = (int)gVrmTable[94];
}

/* The configuration page shown, each frame (CONFIGURATIONHANDLE's): each player's pad number,
 * its vibration run while asked for (MenuActionVib), and its buttons' labels in the chosen layout
 * (D_800C9290's; type 4 a digital pad, 7 an analog one, otherwise none), the vibration's widgets
 * shown when the pad can vibrate. */
void MenuConfigurationShow(Hud68 *s, Scene *m) {
    ScenePage *h = m->m_page;
    int *col;
    int *sel;
    PageData68 *t;
    int i;
    int j;
    u32 k;
    int found;
    int dead; // the workaround's (below)
    Flag68 **c0;

    if (stricmp(h->m_name, "configuration")) {
        return;
    }
    col = ((GameSettings *)m->m_shared)->m_padVibration;
    sel = ((Src68 *)m->m_varBuf)->m_08.m_18;
    t = (PageData68 *)h->m_data;
    // A workaround, with `dead` (below): through c0, GCSE doesn't fold that address into the
    // m_C0 store's, and both givs add the same register
    c0 = s->m_C0;
    for (i = 0; i < 2; i++) {
        sprintf(s->m_B8[i]->m_0C, "%d", *s->m_D8[i]->m_48 + 1);
        if (t->m_F4[i] > 0) {
            do {
                InputRumble(i, ((int *)((u8 *)col + (i << 2)))[0] * 0xFF01);
            } while (0);
            t->m_F4[i]--;
        } else {
            InputRumble(i, 0);
        }
        s->m_C0[i]->m_04 |= 2;
        if (s->m_E0[i] == 4) {
            s->m_B0[i]->m_08 = s->m_E8;
            // A workaround: a dead copy of the m_C0 address (flow deletes it, after loop). It is
            // now the m_C0 giv latest in the body (the third arm's reuses the first's register),
            // loop.c combines the others into it and emits the reduced givs' inits latest-first:
            // the m_C0 init goes before the m_E0 one, so sched1 sets $s7 before the col load
            dead = (int)&c0[i];
            Layout68 *l = D_800C9290[sel[i]];
            for (j = 0; j < 10; j++) {
                s->m_60[i * 10 + j]->m_08 = 0;
                for (k = 0; k < 14; k++) {
                    if (l->m_08[k] == j) {
                        s->m_60[i * 10 + j]->m_08 = s->m_00[k];
                        break;
                    }
                }
            }
        } else if (s->m_E0[i] == 7) {
            s->m_B0[i]->m_08 = s->m_EC;
            Layout68 *l = D_800C9290[sel[i]];
            for (j = 0; j < 10; j++) {
                s->m_60[i * 10 + j]->m_08 = 0;
                found = 0;
                if (j == 3) {
                    if (l->m_44[17] == 2) {
                        s->m_60[i * 10 + 2]->m_08 = s->m_50;
                        s->m_60[i * 10 + 3]->m_08 = s->m_54;
                        found = 1;
                    } else if (l->m_44[19] == 2) {
                        s->m_60[i * 10 + 2]->m_08 = s->m_58;
                        s->m_60[i * 10 + 3]->m_08 = s->m_5C;
                        found = 1;
                    }
                }
                if (!found) {
                    for (k = 0; k < 20; k++) {
                        if (l->m_44[k] == j) {
                            s->m_60[i * 10 + j]->m_08 = s->m_00[k];
                            break;
                        }
                    }
                }
            }
        } else {
            s->m_B0[i]->m_08 = s->m_F0;
            s->m_C0[i]->m_04 &= ~2;
            for (j = 0; j < 10; j++) {
                s->m_60[j + i * 10]->m_08 = 0;
            }
        }
        if (InputCanRumble(i)) {
            s->m_C8[i].m_00->m_04 |= 2;
            s->m_C8[i].m_04->m_04 |= 2;
        } else {
            s->m_C8[i].m_00->m_04 &= ~2;
            s->m_C8[i].m_04->m_04 &= ~2;
        }
    }
    found += dead; // keeps `dead` through CSE (the counter is used)
    // A workaround: eight dead steps of a counter (CSE leaves them, flow deletes them) for the insn
    // count GCSE sees. PRE numbers the hoisted addresses' registers in its hash table's bucket
    // order, the table has about half as many buckets as the function has insns, and reload gives
    // the spilled ones their stack slots in register order: with these, 0x60, 0xB8 and 0xD8 take
    // 0x14, 0x18 and 0x1C as the original's (matching with 7 to 9).
    found++;
    found++;
    found++;
    found++;
    found++;
    found++;
    found++;
    found++;
}

/* A player's pad type changed (the scene's pad-type key): the layout being chosen kept for the
 * old type, and the new type's put in its place. */
void MenuConfigurationPadType(int *v, int a, ScenePlayer *k) {
    Scene *m = k->m_scene;
    ScenePage *h;
    Src68 *src;
    Pair68 *q;
    PageData68 *s;
    GameSettings *d;
    int n;
    int i;
    int x;
    if ((m->m_state == 1) || (m->m_state == 4)) {
        h = m->m_prev;
    } else {
        h = m->m_page;
    }
    src = (Src68 *)m->m_varBuf;
    n = k->m_bit;
    s = (PageData68 *)h->m_data;
    q = &src->m_08;
    i = n - 1;
    d = (GameSettings *)m->m_shared;
    if (s->m_E0[i] != 7) {
        d->m_padLayouts[i] = src->m_08.m_18[i];
    } else {
        d->m_padLayouts[n + 1] = src->m_08.m_18[i];
    }
    x = *v;
    s->m_E0[i] = x;
    if (x != 7) {
        q->m_18[i] = d->m_padLayouts[i];
        s->m_D8[i]->m_50 = 7;
    } else {
        q->m_18[i] = d->m_padLayouts[i + 2];
        s->m_D8[i]->m_50 = 6;
    }
}

/* CONFIGURATIONSTART: each player's layout being chosen from the settings, by its pad's type; the
 * pad-type keys set. */
void MenuConfigurationStart(Scene *m) {
    GameSettings *d = (GameSettings *)m->m_shared;
    Src68 *src = (Src68 *)m->m_varBuf;
    PageData68 *s = (PageData68 *)m->m_page->m_data;
    Pair68 *q = &src->m_08;
    // the types read signed (lb): input.h's are plain chars, unsigned here
    PadTypes *o = InputFindPads();
    int n = o->n;
    int i;

    if (n >= 3) {
        n = 2;
    }
    q->m_18[0] = d->m_padLayouts[0];
    q->m_18[1] = d->m_padLayouts[1];
    for (i = 0; i < n; i++) {
        s->m_E0[i] = (s8)o->type[i];
        if ((s8)o->type[i] != 7) {
            src->m_08.m_18[i] = d->m_padLayouts[i];
        } else {
            src->m_08.m_18[i] = d->m_padLayouts[2 + i];
        }
    }
    SceneSetPadTypeKey(m, 0, MenuConfigurationPadType);
    SceneSetPadTypeKey(m, 1, MenuConfigurationPadType);
}

/* VIB: the pad vibrates for 5 frames (the widget's name's first character the player, '1' on). */
void MenuActionVib(Scene *m, int a, Widget *k) {
    ((PageData68 *)m->m_page->m_data)->m_F4[(s8)k->m_name[0] - '1'] = 5;
}

/* CONFIGURATIONCLOSE: the pad-type keys cleared; going on (b), the layouts chosen saved. */
void MenuConfigurationClose(Scene *m, int b) {
    ScenePage *h;
    int i;

    if (m->m_state == 1 || m->m_state == 4) {
        h = m->m_prev;
    } else {
        h = m->m_page;
    }
    SceneSetPadTypeKey(m, 0, 0);
    SceneSetPadTypeKey(m, 1, 0);
    if (b) {
        GameSettings *d = (GameSettings *)m->m_shared;
        Src68 *src = (Src68 *)m->m_varBuf;
        PageData68 *s = (PageData68 *)h->m_data;

        for (i = 0; i < 2; i++) {
            if (s->m_E0[i] != 7) {
                d->m_padLayouts[i] = src->m_08.m_18[i];
            } else {
                d->m_padLayouts[2 + i] = src->m_08.m_18[i];
            }
        }
    }
}

/* CONFIGURATIONHANDLE */
void MenuConfigurationHandle(Scene *m) {
    if (m->m_page->m_data) {
        MenuConfigurationShow((Hud68 *)m->m_page->m_data, m);
    }
}

/* CURVEOPEN: the lap counter's range and value (p's m_18F, the lap kept), the graph's bounds. */
void MenuCurveOpen(Scene *m) {
    PageData68 *s = (PageData68 *)m->m_page->m_data;
    Sub68 *p = s->m_04;
    int i;
    int j;

    s->m_2160->m_50 = p->m_194->m_C0;
    *s->m_2160->m_48 = p->m_18F + 1;
    s->m_A8 = 0;
    s->m_AC = 0;
    s->m_B0 = 0x7FFFFFFF;
    s->m_B4 = 0x7FFFFFFF;
    for (i = 0; i < p->m_194->m_C0; i++) {
        for (j = 0; j < 3; j++) {
            s->m_A8 = 0x1068;
            s->m_AC = 0x1388;
            s->m_B0 = 0;
            s->m_B4 = 0;
        }
    }
}

/* CURVECLOSE: going on (b), the lap chosen kept. */
void MenuCurveClose(Scene *m, int b) {
    ScenePage *h;
    PageData68 *s;
    Sub68 *p;

    if (m->m_state == 1 || m->m_state == 4) {
        h = m->m_prev;
    } else {
        h = m->m_page;
    }
    s = (PageData68 *)h->m_data;
    p = s->m_04;
    if (b) {
        p->m_18F = *s->m_2160->m_48 - 1;
    }
}

/* A cubic ease: from d at a = b to e at a = c. */
int MenuCurveEase(int a, int b, int c, int d, int e) {
    int t = ((a - b) << 12) / (c - b);
    int k = e - d;
    int v;

    v = (-k * t + 0x800) / 4096 + k;
    v = (v * t + 0x800) / 4096 + k;
    return (v * t + 0x800) / 4096 + d;
}

// The curve's three points, per lap: a lap's position on the track (y, x)
struct Pt68 {
    u16 m_00;
    u16 m_02;
};
struct Laps68c {
    u8 m_00[0xC4];
    Pt68 m_C4[3][5];
};
struct Sub68c {
    u8 m_00[0x194];
    Laps68c *m_194;
};
struct Rec68 {
    u8 m_00[0x34];
    int m_34;
    u8 m_38[0x1C];
    int m_54;
    u8 m_58[0x198 - 0x58];
};
struct Grf68 {
    Rec68 *m_00;
    Sub68c *m_04;
    u8 m_08[0xC];
    int m_14;
    u8 m_18[0x90];
    int m_A8;
    int m_AC;
    int m_B0;
    int m_B4;
    u8 m_B8[0x2160 - 0xB8];
    Tab68 *m_2160;
    Cobjet *m_2164; // the graph's corners
    Cobjet *m_2168;
    Txt68 *m_216C;
    Txt68 *m_2170;
    Txt68 *m_2174;
};
extern "C" {
extern int D_800D5F50;
extern char gMenuIntFormat[];
}

// Links packet p in at ordering table entry ot (ui.h's ADD_PRIM)
#define ADD_PRIM68(ot, p) \
    do { \
        unsigned long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    } while (0)
// The same as a statement expression (ui.h's ADD_PRIM_E)
#define ADD_PRIM68_E(ot, p) \
    ({ \
        unsigned long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })
#define XY68(x, y) (((x) & 0xFFFF) | ((y) << 16))

// Each tick's two packets go through pointers of their own, declared in the
// loop (q for the tick's line, p from the draw mode on, r the copy for the next
// line's tag). The step `r = p; p = r + 2;` is the original's copy and step
// from the copy (addu $a2, $v1, $zero; addiu $v1, $a2, 8) with p and r pinned
// and p behind OPAQUE. CSE makes a copy the head of its class (what later reads
// are rewritten to) only when the source is a hard register or the copy lives
// past the block, so with p a pseudo it steps p from itself; with both hard,
// nothing rewrites the step's r (CSE never replaces a hard register; with p
// pinned alone r is the head and takes p's reads). The step is expanded into a
// temporary copied to $v1; the OPAQUE keeps the later reads on $v1, so the
// temporary dies in that copy and local alloc gives it $v1 (without it CSE
// reads the temporary, which takes $a3).
// The last line's tag is stored through a pointer variable (a plain
// `*t`, not marked as in a struct): stored as r[2], GCC's alias heuristic took it
// as unable to touch gPacketNext and reused the pointer for the last link where
// the original reads the global again.
/* CURVEDRAW: a graph of the three points of the lap: the curve through them, eased, in a frame with ticks. */
extern "C" void MenuCurveDraw(Scene *m) {
    Grf68 *s = (Grf68 *)m->m_page->m_data;
    short c[4];
    int buf[256];
    int sx, sy, x0, x1, w, y0, y1, h;
    int lx, ly, x, y, i, j, k;
    u32 *r;

    CobjetScreenPosition(&gCamera->m_view, s->m_2164, (long *)&c[0]);
    CobjetScreenPosition(&gCamera->m_view, s->m_2168, (long *)&c[2]);
    x0 = c[0] + 10;
    lx = x0;
    y0 = c[1] - 10;
    ly = y0;
    x1 = c[2] - 10;
    w = c[2] - c[0] - 20;
    y1 = c[3] + 10;
    h = y0 - y1;
    if (!w || !h) {
        return;
    }
    k = D_800D5F50 + gGameBike * 8 + s->m_14 * 16;
    sprintf(s->m_216C->m_0C, gMenuIntFormat,
            s->m_04->m_194->m_C4[1][*s->m_2160->m_48 - 1].m_00 * s->m_00[k].m_54 / 4096);
    sprintf(s->m_2170->m_0C, gMenuIntFormat,
            s->m_04->m_194->m_C4[1][*s->m_2160->m_48 - 1].m_02 * s->m_00[k].m_34 / 4096);
    sprintf(s->m_2174->m_0C, gMenuIntFormat, s->m_00[k].m_34);
    sx = (s->m_A8 - s->m_B0) / w;
    sy = (s->m_AC - s->m_B4) / h;
    for (i = 0; i < 3; i++) {
        x = (s->m_04->m_194->m_C4[i][*s->m_2160->m_48 - 1].m_02 - s->m_B0) / sx + x0;
        y = y0 - (s->m_04->m_194->m_C4[i][*s->m_2160->m_48 - 1].m_00 - s->m_B4) / sy;
        if (i != 0) {
            if (i == 1) {
                for (j = lx; j <= x; j++) {
                    buf[j - lx] = MenuCurveEase(j, lx, x, ly, y);
                }
            } else {
                for (j = lx; j <= x; j++) {
                    buf[j - lx] = MenuCurveEase(j, x, lx, y, ly);
                }
            }
            for (j = lx; j < x; j++) {
                u32 a = XY68(j, buf[j - lx]);
                u32 b = XY68(j + 1, buf[j - lx + 1]);
                u32 *e = (u32 *)gPacketNext;

                e[0] = 0x03000000;
                e[1] = 0x4000FFFF;
                e[2] = a;
                e[3] = b;
                ADD_PRIM68_E(gOt + 1, gPacketNext);
                gPacketNext += 0x10;
            }
        }
        lx = x;
        ly = y;
    }
    r = (u32 *)gPacketNext;
    r[0] = 0x05000000;
    r[5] = 0x55555555;
    r[1] = 0x4800FF00;
    r[2] = XY68(x0, y1);
    r[3] = XY68(x0, y0);
    r[4] = XY68(x1, y0);
    ADD_PRIM68_E(gOt + 1, gPacketNext);
    gPacketNext += 0x18;
    for (i = y0; y1 < i; i -= h / 5) {
        u32 *q;
        register u32 *p asm("$3");
        register u32 *r asm("$6");
        q = (u32 *)gPacketNext;
        q[0] = 0x03000000;
        q[1] = 0x4200FF00;
        q[2] = XY68(x0 - 2, i);
        q[3] = XY68(x1, i);
        ADD_PRIM68(gOt + 1, gPacketNext);
        p = (u32 *)gPacketNext;
        p[4] = 0x01000000;
        p += 4;
        p[1] = 0xE1000200;
        {
            unsigned long *ot = gOt + 1;

            gPacketNext = (u8 *)p;
            ADD_PRIM68(ot, gPacketNext);
        }
        r = p;
        p = r + 2;
        OPAQUE(p);
        gPacketNext = (u8 *)p;
        {
            u32 *t = r + 2;

            *t = 0x03000000;
        }
        p[1] = 0x4000FF00;
        p[2] = XY68(x0 - 2, i);
        p[3] = XY68(x0 + 2, i);
        ADD_PRIM68(gOt + 1, gPacketNext);
        gPacketNext += 0x10;
    }
    for (i = x0; i < x1; i += w / 5) {
        u32 *q;
        register u32 *p asm("$3");
        register u32 *r asm("$6");
        q = (u32 *)gPacketNext;
        q[0] = 0x03000000;
        q[1] = 0x4200FF00;
        q[2] = XY68(i, y0 - 2);
        q[3] = XY68(i, y1);
        ADD_PRIM68(gOt + 1, gPacketNext);
        p = (u32 *)gPacketNext;
        p[4] = 0x01000000;
        p += 4;
        p[1] = 0xE1000200;
        {
            unsigned long *ot = gOt + 1;

            gPacketNext = (u8 *)p;
            ADD_PRIM68(ot, gPacketNext);
        }
        r = p;
        p = r + 2;
        OPAQUE(p);
        gPacketNext = (u8 *)p;
        {
            u32 *t = r + 2;

            *t = 0x03000000;
        }
        p[1] = 0x4000FF00;
        p[2] = XY68(i, y0 - 2);
        p[3] = XY68(i, y0 + 2);
        ADD_PRIM68(gOt + 1, gPacketNext);
        gPacketNext += 0x10;
    }
}

/* After the file's data (0x800C92C4): a word chunk_27 and chunk_70 read, and
 * a format chunk_69 reads too (declared above, so not small data) */
int D_800C92C4 = 0;
char gMenuIntFormat[] = "%d";

/* Uninitialized (this file's .sbss, docs/data_map.md ".bss"): two words the
 * game modules' start functions set from their module (m_7C, m_80: chunk_24,
 * 27, 28, 37b) and nothing reads. Between the VRAM bank's file and the menus'
 * file; main's file is the guess. */
extern "C" {
int D_800CBE90, D_800CBE94;
}

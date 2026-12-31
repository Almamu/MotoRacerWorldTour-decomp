#include "common.h"
#include "input.h"
#include "langimg/camera.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"
#include "langimg/module.h"
#include "langimg/scene.h"
#include "langimg/strutil.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <libgpu.h>
#include <stdio.h>

/* main (which LIBSN's startup calls), the heap's sizes, and the menus' code
 * after it: the old chunk_68's tail (docs/matching/issue-69-langimg-chunk68.md)
 */

// A pad's buttons' layout (gPadLayouts' eight, this file's data, 38 words):
// which of the ten slots each button's image goes in, digital then analog, laid
// out as the handlers' table it describes (controls.h's PadHandlers). Only this
// file reads them, so the type stays here.
struct PadLayout {
  int m_id;          // where PadHandlers has its id and type: -1 in each,
  int m_type;        // nothing reads them
  int m_digital[15]; // 0x08: by ConfigPage::m_images' index ([14] is -1 in
                     // each and nothing reads it)
  int m_analog[21];  // 0x44: [17] and [19] also flags (2: the stick's two
                     // images); [20] is -1 in each and nothing reads it
};

void MenuConfigurationShow(ConfigPage *s, Scene *m);

/* After chunk_67's data (0x800C8DBC; its file's or this one's), five words of
 * the game's: a seed chunk_36c sets (chunk_38 reads it), a word GameSetup
 * clears (nothing reads it), the heap's sizes LIBSN's startup reads (_ramsize,
 * 2 MB, and _stacksize, 4 KB; chunk_28 prints the free memory with them) and a
 * word chunk_27 and chunk_70 read, then this file's layouts and their table. */
int gRaceSeed = 0;
int gUnreadGameSetupWord = 0;
int _ramsize = 0x200000;
int _stacksize = 0x1000;
ConfigPage *gConfigPage = 0;
// The layouts, by the configuration chosen (MenuVars::m_padLayouts)
PadLayout gPadLayout0 = {
    -1,
    -1,
    {1, 1, 0, 0, 6, 2, 3, 5, 8, 9, 7, 4, -1, -1, -1},
    {-1, -1, -1, -1, 8, 2, 3, 7, 6, 9, 5, 4, -1, -1, 9, -1, 0, 1, -1, -1, -1}};
PadLayout gPadLayout1 = {-1,
                         -1,
                         {1, 1, 0, 0, 8, 2, 3, 7, 6, 9, 5, 4, -1, -1, -1},
                         {-1, -1, -1, -1, 6,  -1, -1, 5,  8, 9, 7,
                          4,  -1, -1, -1, -1, 0,  1,  -1, 2, -1}};
PadLayout gPadLayout2 = {
    -1,
    -1,
    {1, 1, 0, 0, 6, 2, 3, 5, 8, 4, 7, 9, -1, -1, -1},
    {1, 1, 0, 0, 6, -1, -1, 5, 8, 9, 7, 4, -1, -1, -1, -1, -1, -1, -1, 2, -1}};
PadLayout gPadLayout3 = {-1,
                         -1,
                         {1, 1, 0, 0, 6, 2, 3, 5, 4, 9, 8, 7, -1, -1, -1},
                         {-1, -1, -1, -1, 6, -1, -1, 5, 8, -1, 7,
                          -1, -1, -1, 9,  4, -1, 2,  0, 1, -1}};
PadLayout gPadLayout4 = {
    -1,
    -1,
    {1, 1, 0, 0, 5, 2, 3, 4, 8, 9, 7, 6, -1, -1, -1},
    {-1, -1, -1, -1, -1, 6, -1, -1, 8, 9, 7, 4, -1, -1, 5, 4, 0, 1, -1, 2, -1}};
PadLayout gPadLayout5 = {-1,
                         -1,
                         {1, 1, 0, 0, 3, 5, 6, 2, 8, 9, 7, 4, -1, -1, -1},
                         {-1, -1, -1, -1, 8,  -1, -1, 7, 6, 9, 5,
                          4,  -1, -1, -1, -1, -1, 2,  0, 1, -1}};
PadLayout gPadLayout6 = {-1,
                         -1,
                         {1, 1, 0, 0, 3, 8, 7, 2, 6, 9, 5, 4, -1, -1, -1},
                         {-1, -1, -1, -1, 6,  -1, -1, 5, 8, 4, 7,
                          9,  -1, -1, -1, -1, -1, 2,  0, 1, -1}};
PadLayout gPadLayout7 = {-1,
                         -1,
                         {1, 1, 0, 0, 5, 2, 3, 6, 9, 8, 4, 7, -1, -1, -1},
                         {-1, -1, -1, -1, -1, -1, -1, -1, 8, 4, 7,
                          9,  -1, -1, 5,  6,  0,  1,  -1, 2, -1}};
// The layouts by number
PadLayout *gPadLayouts[8] = {&gPadLayout0, &gPadLayout1, &gPadLayout2,
                             &gPadLayout3, &gPadLayout4, &gPadLayout5,
                             &gPadLayout6, &gPadLayout7};
void GameSetup(void);
int MenuCurveEase(int a, int b, int c, int d, int e);
void MenuConfigurationPadType(Ev *ev, CModule *module, ScenePlayer *k);

/* The game's start: the libraries, the cards, then the main loop. GCC calls
 * __main (the constructor list) first by itself, as the boot executable's main.
 */
int main(void) {
  int i;

  i = 0;
  GameInit();
  GameSetup();
  GameStartHook();
  gDisplay = gDisplayTable.GetDisplay(0);
  for (;;) {
    // ModuleRunner::Frame, called with a frame count too (in $a1, unused):
    // through the method's address as a function of two arguments
    ((int (*)(ModuleRunner *, int))&ModuleRunner::Frame)(&gMr3ModuleRunner,
                                                         i++);
  }
}

/* The configuration page's data (gConfigPage, chunk_27 sets it up): the pad
 * buttons' 24 images, from gVrmTable (MenuConfigurationShow puts them in the
 * layout's slots). */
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

/* The configuration page shown, each frame (CONFIGURATIONHANDLE's): each
 * player's pad number, its vibration run while asked for (MenuActionVib), and
 * its buttons' labels in the chosen layout (gPadLayouts's; type 4 a digital
 * pad, 7 an analog one, otherwise none), the vibration's widgets shown when the
 * pad can vibrate. */
void MenuConfigurationShow(ConfigPage *s, Scene *m) {
  ScenePage *h = m->m_page;
  int *col;
  int *sel;
  ConfigPage *t;
  int i;
  int j;
  u32 k;
  int found;
  int dead; // the workaround's (below)
  Cobjet **c0;

  if (stricmp(h->m_name, "configuration")) {
    return;
  }
  col = ((GameSettings *)m->m_shared)->m_padVibration;
  sel = ((MenuVarBuf *)m->m_varBuf)->m_menu.m_padLayouts;
  t = (ConfigPage *)h->m_data;
  // A workaround, with `dead` (below): through c0, GCSE doesn't fold that
  // address into the m_buttonsShown store's, and both givs add the same
  // register
  c0 = s->m_buttonsShown;
  for (i = 0; i < 2; i++) {
    sprintf(s->m_padNumber[i]->m_letters, "%d", *s->m_layout[i]->m_var + 1);
    if (t->m_vibrationTime[i] > 0) {
      // A workaround (docs/decomp.md, "Loop-note workarounds"): the call in a
      // do-while (0), its loop notes and weight for the original's registers (9
      // off without)
      do {
        InputRumble(i, ((int *)((u8 *)col + (i << 2)))[0] * 0xFF01);
      } while (0);
      t->m_vibrationTime[i]--;
    } else {
      InputRumble(i, 0);
    }
    s->m_buttonsShown[i]->m_flags |= Cobjet::FLAG_SHOWN;
    if (s->m_padTypes[i] == ConfigPage::PAD_DIGITAL) {
      s->m_padType[i]->m_model = s->m_padImages[0];
      // A workaround: a dead copy of the m_C0 address (flow deletes it, after
      // loop). It is now the m_C0 giv latest in the body (the third arm's
      // reuses the first's register), loop.c combines the others into it and
      // emits the reduced givs' inits latest-first: the m_C0 init goes before
      // the m_E0 one, so sched1 sets $s7 before the col load
      dead = (int)&c0[i];
      PadLayout *l = gPadLayouts[sel[i]];
      for (j = 0; j < 10; j++) {
        s->m_buttons[i * 10 + j]->m_sprite = 0;
        for (k = 0; k < 14; k++) {
          if (l->m_digital[k] == j) {
            s->m_buttons[i * 10 + j]->m_sprite = s->m_images[k];
            break;
          }
        }
      }
    } else if (s->m_padTypes[i] == ConfigPage::PAD_ANALOG) {
      s->m_padType[i]->m_model = s->m_padImages[1];
      PadLayout *l = gPadLayouts[sel[i]];
      for (j = 0; j < 10; j++) {
        s->m_buttons[i * 10 + j]->m_sprite = 0;
        found = 0;
        if (j == 3) {
          if (l->m_analog[17] == 2) {
            s->m_buttons[i * 10 + 2]->m_sprite = s->m_images[20];
            s->m_buttons[i * 10 + 3]->m_sprite = s->m_images[21];
            found = 1;
          } else if (l->m_analog[19] == 2) {
            s->m_buttons[i * 10 + 2]->m_sprite = s->m_images[22];
            s->m_buttons[i * 10 + 3]->m_sprite = s->m_images[23];
            found = 1;
          }
        }
        if (!found) {
          for (k = 0; k < 20; k++) {
            if (l->m_analog[k] == j) {
              s->m_buttons[i * 10 + j]->m_sprite = s->m_images[k];
              break;
            }
          }
        }
      }
    } else {
      s->m_padType[i]->m_model = s->m_padImages[2];
      s->m_buttonsShown[i]->m_flags &= ~Cobjet::FLAG_SHOWN;
      for (j = 0; j < 10; j++) {
        s->m_buttons[j + i * 10]->m_sprite = 0;
      }
    }
    if (InputCanRumble(i)) {
      s->m_vibration[i][0]->m_flags |= Cobjet::FLAG_SHOWN;
      s->m_vibration[i][1]->m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      s->m_vibration[i][0]->m_flags &= ~Cobjet::FLAG_SHOWN;
      s->m_vibration[i][1]->m_flags &= ~Cobjet::FLAG_SHOWN;
    }
  }
  found += dead; // keeps `dead` through CSE (the counter is used)
  // A workaround: eight dead steps of a counter (CSE leaves them, flow deletes
  // them) for the insn count GCSE sees. PRE numbers the hoisted addresses'
  // registers in its hash table's bucket order, the table has about half as
  // many buckets as the function has insns, and reload gives the spilled ones
  // their stack slots in register order: with these, 0x60, 0xB8 and 0xD8 take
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

/* A player's pad type changed (the scene's pad-type key): the layout being
 * chosen kept for the old type, and the new type's put in its place. */
void MenuConfigurationPadType(Ev *ev, CModule *module, ScenePlayer *k) {
  Scene *m = k->m_scene;
  ScenePage *h;
  MenuVarBuf *src;
  MenuVars *q;
  ConfigPage *s;
  GameSettings *d;
  int n;
  int i;
  int x;
  if ((m->m_state == 1) || (m->m_state == 4)) {
    h = m->m_prev;
  } else {
    h = m->m_page;
  }
  src = (MenuVarBuf *)m->m_varBuf;
  n = k->m_bit;
  s = (ConfigPage *)h->m_data;
  q = &src->m_menu;
  i = n - 1;
  d = (GameSettings *)m->m_shared;
  if (s->m_padTypes[i] != ConfigPage::PAD_ANALOG) {
    d->m_padLayouts[i] = src->m_menu.m_padLayouts[i];
  } else {
    d->m_padLayouts[n + 1] = src->m_menu.m_padLayouts[i];
  }
  x = ev->val;
  s->m_padTypes[i] = x;
  if (x != ConfigPage::PAD_ANALOG) {
    q->m_padLayouts[i] = d->m_padLayouts[i];
    s->m_layout[i]->m_max = 7;
  } else {
    q->m_padLayouts[i] = d->m_padLayouts[i + 2];
    s->m_layout[i]->m_max = 6;
  }
}

/* CONFIGURATIONSTART: each player's layout being chosen from the settings, by
 * its pad's type; the pad-type keys set. */
void MenuConfigurationStart(Scene *m, int) {
  GameSettings *d = (GameSettings *)m->m_shared;
  MenuVarBuf *src = (MenuVarBuf *)m->m_varBuf;
  ConfigPage *s = (ConfigPage *)m->m_page->m_data;
  MenuVars *q = &src->m_menu;
  // the types read signed (lb): input.h's are plain chars, unsigned here
  PadTypes *o = InputFindPads();
  int n = o->n;
  int i;

  if (n >= 3) {
    n = 2;
  }
  q->m_padLayouts[0] = d->m_padLayouts[0];
  q->m_padLayouts[1] = d->m_padLayouts[1];
  for (i = 0; i < n; i++) {
    s->m_padTypes[i] = (s8)o->type[i];
    if ((s8)o->type[i] != ConfigPage::PAD_ANALOG) {
      src->m_menu.m_padLayouts[i] = d->m_padLayouts[i];
    } else {
      src->m_menu.m_padLayouts[i] = d->m_padLayouts[2 + i];
    }
  }
  m->SetPadTypeKey(0, MenuConfigurationPadType);
  m->SetPadTypeKey(1, MenuConfigurationPadType);
}

/* VIB: the pad vibrates for 5 frames (the widget's name's first character the
 * player, '1' on). */
void MenuActionVib(Scene *m, int a, Widget *k) {
  ((ConfigPage *)m->m_page->m_data)->m_vibrationTime[(s8)k->m_name[0] - '1'] =
      5;
}

/* CONFIGURATIONCLOSE: the pad-type keys cleared; going on (b), the layouts
 * chosen saved. */
void MenuConfigurationClose(Scene *m, int b) {
  ScenePage *h;
  int i;

  if (m->m_state == 1 || m->m_state == 4) {
    h = m->m_prev;
  } else {
    h = m->m_page;
  }
  m->SetPadTypeKey(0, 0);
  m->SetPadTypeKey(1, 0);
  if (b) {
    GameSettings *d = (GameSettings *)m->m_shared;
    MenuVarBuf *src = (MenuVarBuf *)m->m_varBuf;
    ConfigPage *s = (ConfigPage *)h->m_data;

    for (i = 0; i < 2; i++) {
      if (s->m_padTypes[i] != ConfigPage::PAD_ANALOG) {
        d->m_padLayouts[i] = src->m_menu.m_padLayouts[i];
      } else {
        d->m_padLayouts[2 + i] = src->m_menu.m_padLayouts[i];
      }
    }
  }
}

/* CONFIGURATIONHANDLE */
void MenuConfigurationHandle(Scene *m) {
  if (m->m_page->m_data) {
    MenuConfigurationShow((ConfigPage *)m->m_page->m_data, m);
  }
}

/* CURVEOPEN: the lap counter's range and value (p's m_18F, the lap kept), the
 * graph's bounds. */
void MenuCurveOpen(Scene *m, int) {
  StandPage *s = (StandPage *)m->m_page->m_data;
  Motor *p = s->m_motor;
  int i;
  int j;

  s->m_engine->m_max = p->m_config.m_parts->m_engines;
  *s->m_engine->m_var = p->m_config.m_setups[1].m_engine + 1;
  s->m_curveMaxX = 0;
  s->m_curveMaxY = 0;
  s->m_curveMinX = 0x7FFFFFFF;
  s->m_curveMinY = 0x7FFFFFFF;
  for (i = 0; i < p->m_config.m_parts->m_engines; i++) {
    for (j = 0; j < 3; j++) {
      s->m_curveMaxX = 0x1068;
      s->m_curveMaxY = 0x1388;
      s->m_curveMinX = 0;
      s->m_curveMinY = 0;
    }
  }
}

/* CURVECLOSE: going on (b), the lap chosen kept. */
void MenuCurveClose(Scene *m, int b) {
  ScenePage *h;
  StandPage *s;
  Motor *p;

  if (m->m_state == 1 || m->m_state == 4) {
    h = m->m_prev;
  } else {
    h = m->m_page;
  }
  s = (StandPage *)h->m_data;
  p = s->m_motor;
  if (b) {
    p->m_config.m_setups[1].m_engine = *s->m_engine->m_var - 1;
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

extern char gMenuIntFormat[];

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
// `*t`, not marked as in a struct): stored as r[2], GCC's alias heuristic took
// it as unable to touch gPacketNext and reused the pointer for the last link
// where the original reads the global again.
/* CURVEDRAW: a graph of the three points of the lap: the curve through them,
 * eased, in a frame with ticks. */
void MenuCurveDraw(Scene *m) {
  StandPage *s = (StandPage *)m->m_page->m_data;
  short c[4];
  int buf[256];
  int sx, sy, x0, x1, w, y0, y1, h;
  int lx, ly, x, y, i, j, k;
  u32 *r;

  Cobjet::ScreenPosition(&gCamera->m_view, s->m_curveCorners[0], (long *)&c[0]);
  Cobjet::ScreenPosition(&gCamera->m_view, s->m_curveCorners[1], (long *)&c[2]);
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
  k = gGameState.m_p1Bike + gGameState.m_bike * 8 + s->m_bankWord * 16;
  sprintf(s->m_curvePower->m_letters, gMenuIntFormat,
          s->m_motor->m_config.m_parts->m_curve[1][*s->m_engine->m_var - 1].a *
              s->m_motors[k].m_horsepower / 4096);
  sprintf(s->m_curveRpm->m_letters, gMenuIntFormat,
          s->m_motor->m_config.m_parts->m_curve[1][*s->m_engine->m_var - 1].b *
              s->m_motors[k].m_redline / 4096);
  sprintf(s->m_curveRedline->m_letters, gMenuIntFormat,
          s->m_motors[k].m_redline);
  sx = (s->m_curveMaxX - s->m_curveMinX) / w;
  sy = (s->m_curveMaxY - s->m_curveMinY) / h;
  for (i = 0; i < 3; i++) {
    x = (s->m_motor->m_config.m_parts->m_curve[i][*s->m_engine->m_var - 1].b -
         s->m_curveMinX) /
            sx +
        x0;
    y = y0 -
        (s->m_motor->m_config.m_parts->m_curve[i][*s->m_engine->m_var - 1].a -
         s->m_curveMinY) /
            sy;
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
        u32 a = XY(j, buf[j - lx]);
        u32 b = XY(j + 1, buf[j - lx + 1]);
        u32 *e = (u32 *)gPacketNext;

        e[0] = 0x03000000;
        e[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFFFF);
        e[2] = a;
        e[3] = b;
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += 0x10;
      }
    }
    lx = x;
    ly = y;
  }
  r = (u32 *)gPacketNext;
  r[0] = 0x05000000;
  r[5] = GPU_POLYLINE_END;
  r[1] = (GPU_LINE_F3 << GPU_CODE_SHIFT | 0xFF00);
  r[2] = XY(x0, y1);
  r[3] = XY(x0, y0);
  r[4] = XY(x1, y0);
  ADD_PRIM(gOt + 1, gPacketNext);
  gPacketNext += 0x18;
  for (i = y0; y1 < i; i -= h / 5) {
    u32 *q;
    register u32 *p asm("$3");
    register u32 *r asm("$6");
    q = (u32 *)gPacketNext;
    q[0] = 0x03000000;
    q[1] = ((GPU_LINE_F2 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | 0xFF00);
    q[2] = XY(x0 - 2, i);
    q[3] = XY(x1, i);
    ADD_PRIM(gOt + 1, gPacketNext);
    p = (u32 *)gPacketNext;
    p[4] = 0x01000000;
    p += 4;
    p[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    {
      unsigned long *ot = gOt + 1;

      gPacketNext = (u8 *)p;
      ADD_PRIM(ot, gPacketNext);
    }
    r = p;
    p = r + 2;
    OPAQUE(p);
    gPacketNext = (u8 *)p;
    {
      u32 *t = r + 2;

      *t = 0x03000000;
    }
    p[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFF00);
    p[2] = XY(x0 - 2, i);
    p[3] = XY(x0 + 2, i);
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x10;
  }
  for (i = x0; i < x1; i += w / 5) {
    u32 *q;
    register u32 *p asm("$3");
    register u32 *r asm("$6");
    q = (u32 *)gPacketNext;
    q[0] = 0x03000000;
    q[1] = ((GPU_LINE_F2 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | 0xFF00);
    q[2] = XY(i, y0 - 2);
    q[3] = XY(i, y1);
    ADD_PRIM(gOt + 1, gPacketNext);
    p = (u32 *)gPacketNext;
    p[4] = 0x01000000;
    p += 4;
    p[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    {
      unsigned long *ot = gOt + 1;

      gPacketNext = (u8 *)p;
      ADD_PRIM(ot, gPacketNext);
    }
    r = p;
    p = r + 2;
    OPAQUE(p);
    gPacketNext = (u8 *)p;
    {
      u32 *t = r + 2;

      *t = 0x03000000;
    }
    p[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFF00);
    p[2] = XY(i, y0 - 2);
    p[3] = XY(i, y0 + 2);
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x10;
  }
}

/* After the file's data (0x800C92C4): a word chunk_27 and chunk_70 read, and
 * a format chunk_69 reads too (declared above, so not small data) */
StandPage *gStandPage = 0;
char gMenuIntFormat[] = "%d";

/* Uninitialized (this file's .sbss, docs/data_map.md ".bss"): two words the
 * game modules' start functions set from their module (m_levelRoot3,
 * m_levelRoot4: chunk_24, 27, 28, 37b) and nothing reads. Between the VRAM
 * bank's file and the menus' file; main's file is the guess. */
int gLevelRoot3, gLevelRoot4;

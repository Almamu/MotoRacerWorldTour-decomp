#include "common.h"
#include "langimg/anim.h"
#include "langimg/backdrop.h"
#include "langimg/bike.h"
#include "langimg/camera.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/loading.h"
#include "langimg/motobase.h"
#include "langimg/particle.h"
#include "langimg/race.h"
#include "langimg/racehud.h"
#include "langimg/render.h"
#include "langimg/rumble.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/spadstack.h"
#include "langimg/sprite.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/trackvis.h"
#include "langimg/traffic.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "psyq.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-34-langimg-chunk33.md).
 *
 * An entry's m_bits.m_racing is read as its flags' word shifted unsigned
 * (((u32)b->m_flags >> 6) & 1): the original shifts it down (srl), where the
 * bit-field is tested masked (andi 0x40). */

// Codegen: CModuleMr3::DrawView matches only with MatRotationY declared void
// (its result unused; vecmath.h's returns m)
void MatRotationYV(MATRIX *m, MATRIX *s) __asm__("MatRotationY");

// ScanGround by its symbol, for the scratchpad stack's call (it takes a
// function)
void Mr3ScanGroundFn(CModuleMr3 *o) asm("ScanGround__10CModuleMr3");
extern "C" {

extern int gMr3MessageLines[];
extern int gSlipstreamImage0, gSlipstreamImage1, gSlipstreamImage2,
    gSlipstreamImage3; // four images
extern int gSlipstreamFrame[2];
extern short gSlipstreamStep[2];
extern int D_800C677C[1][2]; // where the images go (declared small: its address
                             // built in one register)
/* The start of this chunk's .data (0x800C6770), after chunk_32's word: the two
 * flashes' timers and steps, where the images go, the four images and a table
 * nothing reads by name */
// By player: the slipstream sprites' frame (in 4ths, to 16) and its step by the
// strength
int gSlipstreamFrame[2] = {0, 0};
short gSlipstreamStep[2] = {0, 0};
int D_800C677C_def[8] asm("D_800C677C") = {15, 0, 11, 6, 6, 9, 0, 13};
int gSlipstreamImage0 = 0;
int gSlipstreamImage1 = 0;
int gSlipstreamImage2 = 0;
int gSlipstreamImage3 = 0;
int D_800C67AC[8] = {3, 10, 27, 28, 29, 30, 5, 7};
extern int gRaceFont1, gRaceFont3; // fonts
extern int gGameStateBits;
}

void CModuleMr3::ShowDashboard(int i, void *unused) {
  if (!m_reset) {
    DashboardShow(gScreen->m_right, gScreen->m_bottom);
  }
}

void CModuleMr3::MarkNextPoint(int i) {
  int k = m_playerEntry[i];
  Race *r = m_race;
  RaceEntry *b = 0;
  RacePath *t;
  int j;

  if (k >= 0) {
    b = &r->m_entries[k];
  }
  if (b) {
    t = b->m_path;
    if (t) {
      j = t->m_count - 1;
      do {
        int *e = t->m_points[j].m_1C;
        if (e) {
          if (j == b->m_checkpoint + 1) {
            e[1] |= 2;
          } else {
            e[1] &= ~2;
          }
        }
      } while (--j >= 0);
    }
  }
}

void CModuleMr3::DrawPoints(int a, RaceEntry *l) {
  Screen *scr = gScreen;
  int x;
  int y;
  int m;
  short h[4];
  char buf[16];

  if (!a || !(m_race->m_mode & 0xA8) || !gSettingsSplitMode) {
    x = scr->m_left;
    y = scr->m_top;
    m = 0;
  } else {
    x = scr->m_right;
    y = scr->m_top;
    m = 0x20;
  }
  gFontFlags = m;
  if (gFontMode != 8 || gFontGrey) {
    gFontMode = 8;
    gFontGrey = 0;
    FontSetColour();
  }
  if (gFontColour != 0xFFFFFF) {
    gFontColour = 0xFFFFFF;
    FontSetColour();
  }
  FontDraw((Font *)gRaceFont1, Text(0x32), x, y, h);
  if (gFontColour != 0xFFFF) {
    gFontColour = 0xFFFF;
    FontSetColour();
  }
  y += h[3];
  IntToStr(buf, l->m_points);
  FontDraw((Font *)gRaceFont3, buf, x, y, h);
  if (l->m_pointsToAdd > 0) {
    y += h[3];
    IntToStr(buf, l->m_pointsToAdd);
    FontDraw((Font *)gRaceFont1, buf, x, y, h);
  }
  TrickMsgDraw((TrickMsg *)gTrickMsg, a, l);
}

// The table row read through one pointer bumped between its two words keeps GCC
// from strength-reducing them (the original indexes it from n each pass). The
// images' address in a local of its own puts its lui before the text's stores,
// as the original (the permuter's).
void CModuleMr3::DrawSlipstream(int i) {
  int k;
  RaceEntry *b;
  Race *r;
  int on = m_f.m_active; // the flag read into an int: the original
                         // sign-extends it (negu)

  if (!on) {
    return;
  }
  if (!gSlipstreamImage0) {
    int a = (int)gVrmTable[27];
    int b = (int)gVrmTable[26];
    int c = (int)gVrmTable[25];
    int d = (int)gVrmTable[24];
    gSlipstreamImage0 = a;
    gSlipstreamImage1 = b;
    gSlipstreamImage2 = c;
    gSlipstreamImage3 = d;
  }
  k = m_playerEntry[i];
  r = m_race;
  b = 0;
  if (k >= 0) {
    b = &r->m_entries[k];
  }
  if (b && (int)(b->m_flags << 26) >> 27 == 1) {
    int v = ((CobjetMotoHumain *)b->m_bike)->m_slipstream;
    if (v > 0x1000) {
      v = 0x1000;
    }
    if (v >= 0x400) {
      Screen *scr;
      int n;
      int *imgs;
      int *p;
      int x;
      int y;
      gSlipstreamStep[i] = (v & 0x1E00) >> 10;
      gSlipstreamFrame[i] += gSlipstreamStep[i];
      if (gSlipstreamFrame[i] >= 0x10) {
        gSlipstreamFrame[i] = 0;
      }
      gSpriteMode = 0;
      gSpriteLevel = 0x80;
      gSpriteColour = 0xFFFFFF;
      scr = gScreen;
      n = gSlipstreamFrame[i] >> 2;
      imgs = &gSlipstreamImage0;
      p = imgs + n;
      x = scr->m_right;
      y = scr->m_top;
      do {
        int *e = D_800C677C[n];
        int tx = *e++ - 0x20;
        int ty = *e + 0x20;
        SpriteDraw((VrmTexture *)*p--, 0, x + tx, y + ty);
      } while (--n >= 0);
    } else {
      gSlipstreamFrame[i] = 0;
      gSlipstreamStep[i] = 0;
    }
  }
}

void CModuleMr3::MarkCells(WorldCell **z, int n) {
  Cobjet *last = 0;
  int test = 0;
  int skip;
  Cobjet *s;

  if (!m_replaying || gGameTrack == 1) {
    test = 1;
  }
  s = *(Cobjet **)m_chars; // the first player's character (chunk_38's)
  skip = 0;
  if (s && (m_race->m_kind == 1 || (s->m_flags & 0x200))) {
    skip = 1;
  }
  test &= 1;
  if (skip) {
    test = 0;
  }
  for (; n; n--, z++) {
    WorldCell *e = *z;
    int k;
    Cobjet **q;
    if (test && !TrackVisCell(gTrackVis, &e->m_x)) {
      *z = 0;
      continue;
    }
    // signed, as the original reads it (lh): bit 15, the visited mark, is clear
    // here
    k = (short)e->m_count;
    q = (Cobjet **)e->m_objects;
    for (; k; k--) {
      Cobjet *x = *q++;
      if (x && x != last) {
        last = x;
        if (!(x->m_flags & 0x10)) {
          x->m_flags |= 0x10;
        }
      }
    }
  }
}

void CModuleMr3::MarkObjects() {
  CobjetList *l = (CobjetList *)m_objects;
  int n = l->m_count;
  Cobjet **p = l->m_items;
  Vector3 v;
  int d[2];

  for (; n; n--) {
    Cobjet *e = *p++;
    if (e && (e->m_flags & 0xE) == 2) {
      Model *x = (Model *)CobjetGetModel(e);
      if (x) {
        ModelMesh *y = x->m_mesh;
        v = e->m_pos;
        if (FrustumContains((Frustum *)&gFrustumSmall, &v, y->m_radius,
                            m_world->m_viewDistance, d)) {
          e->m_flags |= 0x10;
        }
      }
    }
  }
}

void CModuleMr3::ScanGround() {
  int k;
  WorldCell **p;

  FrustumScanGround((Frustum *)&gFrustumSmall, (int)m_world->m_visA,
                    (int)m_world->m_visB, (int)m_world->m_visC,
                    &m_world->m_countA, &m_world->m_countB, &m_world->m_countC);
  k = m_world->m_countA;
  p = m_world->m_visA;
  while (k--) {
    (*p++)->m_count &= 0x7FFF;
  }
  k = m_world->m_countB;
  p = m_world->m_visB;
  while (k--) {
    (*p++)->m_count &= 0x7FFF;
  }
  k = m_world->m_countC;
  p = m_world->m_visC;
  while (k--) {
    (*p++)->m_count &= 0x7FFF;
  }
}

// The race's bike k, or 0
static inline RaceEntry *RaceEntryAt33(Race *r, int k) {
  RaceEntry *b = 0;

  if (k >= 0) {
    b = &r->m_entries[k];
  }
  return b;
}

extern "C" {
extern int gWorldViews; // the players' WorldViews (world.h), declared small:
                        // its address is an la
}

// A matrix's translation set from a vector
static inline void SetTrans33(MATRIX *m, Vector3 *v) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;

  m->t[0] = x;
  m->t[1] = y;
  m->t[2] = z;
}

/* A player's view drawn: the camera's matrix for the frustum, then, by the
 * player's flags, the course's items (in three lists, with their sounds)
 * and the bike's position for the overlay. */
void CModuleMr3::DrawView(int i) {
  u32 f = ((u32 *)m_playerFlags)[i]; // through a pointer: i * 4 + the array,
                                     // as the original adds them
  MATRIX t;
  MATRIX u;

  TrackVisSetPlayer(gTrackVis, i);
  {
    MATRIX m;

    MatRotationYV(&m, &gCamera->m_inverse);
    t = m;
  }
  u = t;
  {
    Vector3 v = gCamera->m_pos;

    SetTrans33(&t, &v);
  }
  FrustumTransform(&gFrustum, &t);
  if ((f >> 3) & 1) {
    int sp, sp2, j;

    SpadStackCall((void *)Mr3ScanGroundFn, this);
    GteSetViewMatrix(0, m_viewScale);
    WorldViewBeginFrame(&((WorldView *)&gWorldViews)[i]);
    sp = SetSp(0x1F8003F0);
    MarkCells(m_world->m_visA, m_world->m_countA);
    SetSp(sp);
    WorldDraw();
    sp2 = SetSp(0x1F8003F0);
    MarkCells(m_world->m_visB, m_world->m_countB);
    for (j = 0; j < m_world->m_countB; j++) {
      WorldViewAddSector(&((WorldView *)&gWorldViews)[i], m_world->m_visB[j],
                         0);
    }
    MarkCells(m_world->m_visC, m_world->m_countC);
    for (j = 0; j < m_world->m_countC; j++) {
      WorldViewAddSector(&((WorldView *)&gWorldViews)[i], m_world->m_visC[j],
                         1);
    }
    SetSp(sp2);
    WorldViewDraw(&((WorldView *)&gWorldViews)[i]);
  }
  if ((f >> 1) & 1) {
    Vector3 v;

    CobjetGetPosition((Cobjet *)RaceEntryAt33(m_race, m_playerEntry[i])->m_bike,
                      &v);
    SpadStackCall((void *)BackdropDraw, m_backdrop, i, 0);
  }
}

void CModuleMr3::InitShadows() {
  int i;
  Vector3 v;
  Vector3 lo;
  Vector3 hi;
  RaceEntry *b = m_race->m_entries;

  for (i = 0; i < 5; b++, i++) {
    if (((u32)b->m_flags >> 6) & 1) {
      /* do/while (0), a workaround (the permuter's): without it GCC
       * hoists &v out of the loop */
      do {
        v = b->m_bike->Cobjet::m_pos;
        b->m_riderShadowOn = 0;
        ShadowInit(&b->m_shadows, &v, 0x20);
      } while (0);
      ShadowInit(&b->m_riderShadow, &v, 0x20);
      b->m_modelLo.vz = 0x7FFFFFFF;
      b->m_modelLo.vy = 0x7FFFFFFF;
      b->m_modelLo.vx = 0x7FFFFFFF;
      b->m_modelHi.vz = 0x80000000;
      b->m_modelHi.vy = 0x80000000;
      b->m_modelHi.vx = 0x80000000;
      AnimSubtreeBounds(&b->m_anim, 0, &b->m_modelLo, &b->m_modelHi, 1);
      b->m_riderLo.vz = 0x7FFFFFFF;
      b->m_riderLo.vy = 0x7FFFFFFF;
      b->m_riderLo.vx = 0x7FFFFFFF;
      b->m_riderHi.vz = 0x80000000;
      b->m_riderHi.vy = 0x80000000;
      b->m_riderHi.vx = 0x80000000;
      AnimChannelBounds(&b->m_anim, 0, &b->m_bikeLo, &b->m_bikeHi, 1);
      AnimSubtreeBounds(&b->m_anim, 1, &lo, &hi, 1);
      VecMin(&b->m_bikeLo, &lo);
      VecMax(&b->m_bikeHi, &lo);
      VecMin(&b->m_bikeLo, &hi);
      VecMax(&b->m_bikeHi, &hi);
      AnimSubtreeBounds(&b->m_anim, 0x15, &lo, &hi, 1);
      VecMin(&b->m_bikeLo, &lo);
      VecMax(&b->m_bikeHi, &lo);
      VecMin(&b->m_bikeLo, &hi);
      VecMax(&b->m_bikeHi, &hi);
    }
  }
}

void CModuleMr3::QuitHook() {}

// The count and the flag 1 set before the bikes' table is read (the prologue
// sets them first), the vector copied field by field with the flag stored
// between its loads and stores, a bike pointer and count of the second walk's
// own, c bumped before f, and the vtable entry called as returning int (its
// table in $v1).
void CModuleMr3::DrawShadows() {
  int i;
  int j;
  RaceEntry *b;
  Vector3 v;
  MATRIX m;
  int *f;
  int *c;
  int one;

  i = 0;
  one = 1;
  b = m_race->m_entries;
  for (; i < 5; b++, i++) {
    if (((u32)b->m_flags >> 6) & 1) {
      if (b->m_crashing) {
        if (!b->m_riderShadowOn) {
          {
            long x = b->m_crash.m_riderMatrix.t[0];
            long y = b->m_crash.m_riderMatrix.t[1];
            long z = b->m_crash.m_riderMatrix.t[2];

            b->m_riderShadowOn = one;
            v.vx = x;
            v.vy = y;
            v.vz = z;
          }
          ShadowPlace(&b->m_riderShadow, &v);
        }
        b->Box(&m, 0x4CC);
        ShadowUpdate(&b->m_shadows, b->m_bike->m_matp, &b->m_bikeLo,
                     &b->m_bikeHi);
        ShadowUpdate(&b->m_riderShadow, &m, &b->m_riderLo, &b->m_riderHi);
      } else {
        b->m_riderShadowOn = 0;
        ShadowUpdate(&b->m_shadows, b->m_bike->m_matp, &b->m_modelLo,
                     &b->m_modelHi);
      }
    }
  }
  for (j = 0, c = m_viewScreen, f = (int *)m_playerFlags; j < 2;
       c++, j++, f++) {
    if (*f & 1) {
      Display *g = gDisplay;
      g->SelectScreen(*c);
      RaceEntry *b = m_race->m_entries;
      int i;

      for (i = 0; i < 5; b++, i++) {
        if (((u32)b->m_flags >> 6) & 1 && !b->m_hidden) {
          ShadowDraw(&b->m_shadows, j);
          if (b->m_riderShadowOn) {
            ShadowDraw(&b->m_riderShadow, j);
          }
        }
      }
    }
  }
}

char *RaceModeName(int i) {
  switch (i) {
  case 0:
    return "UNUSED";
  case 1:
    return "NOTSTARTED";
  case 2:
    return "RUNNING";
  case 3:
    return "ARRIVED";
  case 4:
    return "ELIMINATED";
  }
  return "ERROR";
}

static inline int Mr3MessageAdd(CModuleMr3 *o, u32 i, char *a, int b, int img,
                                int c, int d) {
  return HudFeedAdd((HudFeed *)o->m_feeds[i], a, b, img, c, 0, 300, d);
}
int CModuleMr3::Message(char *a, int b, u32 i, int k, int c, int d) {
  int r = -1;

  if (i < 2 && m_feeds[i]) {
    if (k >= 0) {
      if (k < 5) {
        r = k;
      } else {
        r = 4;
      }
    } else {
      r = 0;
    }
    c &= 0xFFFFFF;
    // The image's index scaled by hand: indexed, GCC built m_310's address
    // first.
    r = Mr3MessageAdd(this, i, a, b,
                      *(int *)((u8 *)gMr3MessageLines + (r << 2)), c, d);
  }
  return r;
}

void Mr3Entry15(void) {}

// The speed with its lap bonus in a block-local sum, so the product of the
// multiply by 0xB33 shares its register
void CModuleMr3::DrawCrouch(Display *g, int i, int a) {
  int k;
  Race *r;
  RaceEntry *b;
  CobjetMotoHumain *st;
  Screen *s;
  int q;
  int v;
  int h;
  int w;
  int lo;
  int sc = 0xB33;
  int x;
  VrmTexture *img;

  if (!g) {
    return;
  }
  k = m_playerEntry[i];
  r = m_race;
  b = 0;
  if (k >= 0) {
    b = &r->m_entries[k];
  }
  if (!b) {
    return;
  }
  st = (CobjetMotoHumain *)b->m_bike;
  if (!st->m_human || !st->m_motorKind) {
    return;
  }
  s = g->SelectScreen(m_hudScreen[i]);
  v = st->m_crouch.m_value;
  q = st->m_crouchRate / 4;
  h = st->m_takeoffCrouchRate / 2;
  m_gaugeFlash[i] -= 0x51;
  if (m_gaugeFlash[i] < 0) {
    m_gaugeFlash[i] = 0;
  }
  if (h != m_gaugeLast[i]) {
    m_gaugeLast[i] = h;
    m_gaugeFlash[i] = 0x1000;
  }
  lo = v - 0x1000;
  {
    int d = m_gaugeLast[i] - lo - q;
    int u = v + q;

    u += (m_gaugeFlash[i] * d) >> 12;
    w = (u * sc >> 12) + 0x666;
  }
  gSpriteLevel = 0x80;
  img = (VrmTexture *)gVrmTable[151];
  gSpriteMode = 0;
  {
    int y = s->m_right - 1;

    x = y - (img->m_u1 - img->m_u0);
  }
  if (!i && a) {
    x = s->m_left;
  }
  SpriteDrawScaled(img, 0x220, x + 0x21, s->m_top + m_crouchY, 0x1000, w, 0);
}

extern "C" {}

/* The race's frame: its state, then (unless paused) the bikes' frame
 * (CModuleMr3::BikesFrame), their paths, the HUD's lines and the cameras, the
 * countdown's sounds, the views. */
int CModuleMr3::Frame() {
  int two = (m_race->m_mode & 0xA8) != 0;
  int ran = 0;
  int a, v;

  if (!m_replaying) {
    gRumbleOn = 1;
  } else {
    gRumbleOn = 0;
  }
  gRace = (CModuleMr3 *)gModuleAdding;
  CModuleKeepFrame(this);
  m_ended = 0;
  EndCrashes();
  SPAD_STACK(0x1F8003F8);
  FrameBegin();
  SPAD_STACK_END();
  if (!m_ended && !m_paused) {
    m_bikesStep = m_bikesState != 0;
    SPAD_STACK(0x1F800300);
    HudListUpdate(gHud, 0);
    SPAD_STACK_END();
    HudFeedUpdate((HudFeed *)m_feeds[0]);
    if (m_feeds[1]) {
      HudFeedUpdate((HudFeed *)m_feeds[1]);
    }
    if (m_reset || (m_steps->m_clockOn)) {
      if (m_race->m_kind != 1) {
        ClockUpdate();
      }
      m_hudRedraw |= m_race->m_hudRedraw || m_reset;
      switch (m_race->m_kind) {
      case 1:
        break;
      case 2:
        CountdownUpdate();
        break;
      case 3:
      case 4:
        RacingUpdate();
        break;
      case 5:
      case 6:
        EndMenu();
        break;
      case 7:
      case 8:
        EndMenuRanked();
        break;
      }
      if ((m_bikesStep = m_bikesStep && m_bikesState)) {
        BikesFrame();
        ran = 1;
        SPAD_STACK(0x1F8003F8);
        ParticlesStep(&gParticles);
        SPAD_STACK_END();
        if (gGameMode == 2) {
          int i;
          RaceEntry *b;

          for (i = 0, b = m_race->m_entries; i < 5; b++, i++) {
            if ((b->m_flags & 0x7E) == 0x42 && b->Checkpoints(this)) {
              b->SetMode(3);
              if (!m_replaying) {
                m_race->SortPlaces(0);
                {
                  int p = m_race->m_placeOf[i];

                  b->m_place = p;
                }
              }
              EntryFinished(b, i);
            }
          }
        }
        if (m_race->m_mode == 2) {
          Mr3ScriptUpdate(m_script, this);
        }
        AnimListUpdate((AnimList *)m_animList, gTimerGameTime);
        SPAD_STACK(0x1F8003F8);
        TrafficUpdate((Traffic *)m_traffic, m_track);
        SPAD_STACK_END();
        if (gRaceGap) {
          int k;

          k = two;
          do {
            RaceGapSlide((RaceGap *)gRaceGap, k);
          } while (--k >= 0);
        }
        if (gTrickMsg) {
          int k;

          k = two;
          do {
            TrickMsgUpdate((TrickMsg *)gTrickMsg, k,
                           RaceEntryAt33(m_race, m_playerEntry[k]));
          } while (--k >= 0);
        }
        if (two) {
          RaceEntry *b = RaceEntryAt33(m_race, m_playerEntry[1]);

          if (b) {
            b->m_bike->GetPlace(&a, &v);
            TrackVisSetPlayer(gTrackVis, 1);
            TrackVisFollow(gTrackVis, v);
          }
        }
        {
          RaceEntry *b = RaceEntryAt33(m_race, m_playerEntry[0]);

          if (b) {
            b->m_bike->GetPlace(&a, &v);
            if (a) {
              v = 0;
            }
            TrackVisSetPlayer(gTrackVis, 0);
            TrackVisFollow(gTrackVis, v);
          }
        }
      }
      {
        int k;

        k = 2;
        do {
          Mr3PicUpdate(&m_pics[k]);
        } while (--k >= 0);
      }
    }
    {
      Race *r = m_race;
      int t = r->m_clock;

      if ((u32)(r->m_kind - 2) < 2) {
        if (t < -5499 || !D_800CB374) {
          StartLightsInit((StartLights *)&gStartLights, t);
        } else if ((u32)(t + 5499) < 7000) {
          StartLightsUpdate((StartLights *)&gStartLights, t);
        }
      }
    }
    if (m_race->m_kind == 1) {
      IntroUpdate();
    }
    SPAD_STACK(0x1F8003F8);
    SeqSetStep(m_seqs);
    SPAD_STACK_END();
  }
  SPAD_STACK(0x1F8003F8);
  FrameRecord();
  SPAD_STACK_END();
  if (!m_ended) {
    if (m_replaying) {
      GameMenuFillResultPages(m_gameMenu, m_race);
    }
    CamerasUpdate();
    SPAD_STACK(0x1F8003F8);
    UpdateFrustums();
    SPAD_STACK_END();
    if (!m_reset && m_bikesStep && m_bikesState == 1) {
      SoundsUpdate(ran);
    }
  }
  if (m_bikesState < 0) {
    m_bikesState++;
  }
  gRace = 0;
  m_reset = 0;
  if (m_gameMenu->m_resumeWait > 0) {
    m_gameMenu->m_resumeWait--;
  }
  return 1;
}

void CModuleMr3::CountEntries() {
  Race *r = m_race;
  RaceEntry *p;
  RaceEntry *end;
  RaceEntry *e2;
  int n;
  int m;
  int one;

  m_318 = r->m_mode;
  m_31C = r->m_kind;
  m_320 = r->m_laps;
  n = 0;
  end = &r->m_entries[0];
  p = &r->m_entries[4];
  do {
    if (((u32)p->m_flags >> 6) & 1) {
      n++;
    }
  } while (p-- != end);
  m_racing = n;
  one = 1;
  m = 0;
  e2 = &m_race->m_entries[0];
  p = &m_race->m_entries[4];
  do {
    if (((u32)p->m_flags >> 6) & 1 && (int)(p->m_flags << 26) >> 27 == one) {
      m++;
    }
  } while (p-- != e2);
  m_playersRacing = m;
  m_screens = (m_race->m_mode & 0xA8) ? 2 : 1;
}

int CModuleMr3::FrameBegin() {
  int i;

  m_paused = gTimerPaused;
  m_race->m_hudRedraw = 0;
  m_recordFrame = 0;
  m_bikesStep = 1;
  if (m_reset || (m_steps->m_clockOn)) {
    int a = -1;
    if (!m_paused && !m_reset) {
      m_recordFrame = 1;
      a = ReplayPlay();
    }
    TimerEndFrame((Timer *)&gTimerSmall, a);
    CanimGameClockUpdate();
  }
  if (m_reset) {
    StartSeqs();
  }
  for (i = 3; i >= 0; i--) {
    ((int *)m_kindSeen)[i] = 0; // one per object kind (chunk_03)
  }
  // The players' flags as words: b0 cleared and b1-b9 set for the second, b0-b9
  // for the first
  ((int *)m_playerFlags)[1] = (((int *)m_playerFlags)[1] & ~1) | 0x3FE;
  ((int *)m_playerFlags)[0] |= 0x3FF;
  if ((m_race->m_mode & 0xA8) && (m_steps->m_clockOn) && m_race->m_kind != 1) {
    gGameStateBits |= 0x10;
  } else {
    gGameStateBits &= ~0x10;
  }
  if (m_00b >> 7) { // m_f.m_b7, read unsigned
    FrustumClearCells((Frustum *)&gFrustumSmall);
    NextIntroSeq();
  }
  CountEntries();
  return 1;
}

// Seq's flags word (m_state to m_count) read whole: the original shifts m_mode
// out of it and compares that, where the bit-field is compared masked (and
// 0xFC0, 0x80)
static inline u32 SeqWord33(Seq *s) { return *(u32 *)((char *)s + 0x18); }

int CModuleMr3::StartSeqs() {
  Seq *s;

  PlacesLayout();
  for (s = m_seqs->m_first; s; s = s->m_next) {
    if (((SeqWord33(s) >> 6) & 0x3F) == 2) { // m_mode
      SeqStart(s, 1, 0, -1);
    }
  }
  if (m_steps->m_seqs[10]) {
    SeqStart(m_steps->m_seqs[10], 1, 1, -1);
  }
  return 1;
}

int CModuleMr3::FrameRecord() {
  if (m_recordFrame) {
    ReplayRecord();
    ReplayCheck();
  }
  return 1;
}

int CModuleMr3::EndCrashes() {
  int i;

  if (m_restart) {
    RaceEntry *b = m_race->m_entries;
    for (i = 0; i < 5; b++, i++) {
      if (((u32)b->m_flags >> 6) & 1 && b->m_crashing) {
        b->m_crashing = 0;
        b->m_crashStart = 0;
        b->m_crashDone = 0;
        b->m_putBack = 1;
        ((RaceEntry *)b)->CrashEnd();
      }
    }
    RaceReset();
    m_restart = 0;
  }
  return 1;
}

/* After the file's strings: the panel images Mr3MessageAdd is given, by
 * kind (0x800C6804) */
int gMr3MessageLines[5] = {0x10, 0x13, 0x12, 0x11, 0x14};

#include "common.h"
#include "langimg/anim.h"
#include "langimg/backdrop.h"
#include "langimg/bike.h"
#include "langimg/camera.h"
#include "langimg/dashboard.h"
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
#include "langimg/racepanel.h"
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
#include <libapi.h>

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-34-langimg-chunk33.md).
 *
 * An entry's m_bits.m_racing is read as its flags' word shifted unsigned
 * (((u32)b->m_flags >> 6) & 1): the original shifts it down (srl), where the
 * bit-field is tested masked (andi 0x40). */

/* The start of this chunk's .data (0x800C6770), after chunk_32's word: the two
 * flashes' timers and steps, where the images go, the four images and a table
 * nothing reads by name */
// By player: the slipstream sprites' frame (in 4ths, to 16) and its step by the
// strength
int CModuleMr3::s_slipstreamFrame[2] = {0, 0};
short CModuleMr3::s_slipstreamStep[2] = {0, 0};
int CModuleMr3::s_slipstreamOffsets[4][2] = {{15, 0}, {11, 6}, {6, 9}, {0, 13}};
int CModuleMr3::s_slipstreamImage0 = 0;
int CModuleMr3::s_slipstreamImage1 = 0;
int CModuleMr3::s_slipstreamImage2 = 0;
int CModuleMr3::s_slipstreamImage3 = 0;
int gUnreadCornerChannels[8] = {3, 10, 27, 28, 29, 30, 5, 7};

void CModuleMr3::ShowDashboard(int i, HudLayout *layout) {
  if (!m_reset) {
    Dashboard::Show(gScreen->m_right, gScreen->m_bottom);
  }
}

void CModuleMr3::MarkNextPoint(int i) {
  int entryIndex = m_playerEntry[i];
  Race *race = m_race;
  RaceEntry *entry = race->EntryAt(entryIndex);
  RacePath *path;
  int j;

  if (entry) {
    path = entry->m_path;
    if (path) {
      j = path->m_count - 1;
      do {
        // its second word's bit 1 (the marker's meaning isn't known: only
        // this sets it)
        int *marker = path->m_points[j].m_marker;
        if (marker) {
          if (j == entry->m_checkpoint + 1) {
            marker[1] |= 2;
          } else {
            marker[1] &= ~2;
          }
        }
      } while (--j >= 0);
    }
  }
}

void CModuleMr3::DrawPoints(int player, RaceEntry *entry) {
  Screen *scr = gScreen;
  int x;
  int y;
  int flags;
  RECT drawn;
  char buf[16];

  if (!player || !(m_race->m_mode & Race::MODES_TWO_PLAYERS) ||
      !gGameState.m_settings.m_splitMode) {
    x = scr->m_left;
    y = scr->m_top;
    flags = Font::ALIGN_LEFT;
  } else {
    x = scr->m_right;
    y = scr->m_top;
    flags = Font::ANCHOR_X_RIGHT;
  }
  Font::s_flags = flags;
  if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey) {
    Font::s_mode = Font::MODE_COLOUR;
    Font::s_grey = 0;
    Font::SetColour();
  }
  if (Font::s_colour != RGB(0xFF, 0xFF, 0xFF)) { // white
    Font::s_colour = RGB(0xFF, 0xFF, 0xFF);
    Font::SetColour();
  }
  gRaceFont0[1]->Draw(Text(0x32), x, y, &drawn); // the points' title
  if (Font::s_colour != RGB(0xFF, 0xFF, 0)) {    // yellow
    Font::s_colour = RGB(0xFF, 0xFF, 0);
    Font::SetColour();
  }
  y += drawn.h;
  IntToStr(buf, entry->m_points);
  gRaceFont0[3]->Draw(buf, x, y, &drawn);
  if (entry->m_pointsToAdd > 0) {
    y += drawn.h;
    IntToStr(buf, entry->m_pointsToAdd);
    gRaceFont0[1]->Draw(buf, x, y, &drawn);
  }
  Singleton<TrickMsg>::Get()->Draw(player, entry);
}

// The table row read through one pointer bumped between its two words keeps GCC
// from strength-reducing them (the original indexes it from n each pass). The
// images' address in a local of its own puts its lui before the text's stores,
// as the original (the permuter's).
void CModuleMr3::DrawSlipstream(int i) {
  int entryIndex;
  RaceEntry *entry;
  Race *race;
  int on = m_f.m_active; // the flag read into an int: the original
                         // sign-extends it (negu)

  if (!on) {
    return;
  }
  if (!s_slipstreamImage0) {
    // the four images (Vrm::s_table's 27 down to 24), the smallest first
    int image0 = (int)Vrm::s_table[27];
    int image1 = (int)Vrm::s_table[26];
    int image2 = (int)Vrm::s_table[25];
    int image3 = (int)Vrm::s_table[24];
    s_slipstreamImage0 = image0;
    s_slipstreamImage1 = image1;
    s_slipstreamImage2 = image2;
    s_slipstreamImage3 = image3;
  }
  entryIndex = m_playerEntry[i];
  race = m_race;
  entry = 0;
  if (entryIndex >= 0) {
    entry = &race->m_entries[entryIndex];
  }
  if (entry && entry->Kind() == RaceEntry::KIND_PLAYER) {
    int strength = ((CobjetMotoHumain *)entry->m_bike)->m_slipstream;
    if (strength > ONE) {
      strength = ONE;
    }
    if (strength >= ONE / 4) {
      Screen *scr;
      int n;
      int *imgs;
      int *image;
      int x;
      int y;
      // a step of 0 to 7 by the strength's eighths (bits 9-12)
      s_slipstreamStep[i] = (strength & 0x1E00) >> 10;
      s_slipstreamFrame[i] += s_slipstreamStep[i];
      if (s_slipstreamFrame[i] >= 16) {
        s_slipstreamFrame[i] = 0;
      }
      gSpriteMode = 0;
      gSpriteLevel = 0x80; // the sprites' full level
      gSpriteColour.m_word = RGB(0xFF, 0xFF, 0xFF);
      scr = gScreen;
      n = s_slipstreamFrame[i] >> 2;
      imgs = &s_slipstreamImage0;
      image = imgs + n;
      x = scr->m_right;
      y = scr->m_top;
      do {
        int *offset = s_slipstreamOffsets[n];
        int dx = *offset++ - 0x20;
        int dy = *offset + 0x20;
        ((VrmTexture *)*image--)->Draw(0, x + dx, y + dy);
      } while (--n >= 0);
    } else {
      s_slipstreamFrame[i] = 0;
      s_slipstreamStep[i] = 0;
    }
  }
}

void CModuleMr3::MarkCells(WorldCell **z, int n) {
  Cobjet *last = 0;
  int test = 0; // the cells tested against the track's visibility
  int skip;
  Cobjet *character;

  if (!m_replaying || gGameState.m_track == 1) { // track 1's replays too
    test = 1;
  }
  character = *(Cobjet **)m_chars; // the first player's character (chunk_38's)
  skip = 0;
  if (character && (m_race->m_kind == Race::STATE_INTRO ||
                    (character->m_flags & Cobjet::FLAG_MOVED))) {
    skip = 1;
  }
  test &= 1;
  if (skip) {
    test = 0;
  }
  for (; n; n--, z++) {
    WorldCell *cell = *z;
    int count;
    Cobjet **object;
    if (test && !Singleton<TrackVis>::Get()->Cell(cell)) {
      *z = 0;
      continue;
    }
    // signed, as the original reads it (lh): bit 15, the visited mark, is clear
    // here
    count = (short)cell->m_count;
    object = cell->m_objects;
    for (; count; count--) {
      Cobjet *x = *object++;
      if (x && x != last) {
        last = x;
        if (!(x->m_flags & Cobjet::FLAG_VISIBLE)) {
          x->m_flags |= Cobjet::FLAG_VISIBLE;
        }
      }
    }
  }
}

void CModuleMr3::MarkObjects() {
  CobjetList *list = m_objects;
  int n = list->m_count;
  Cobjet **item = list->m_items;
  Vector3 pos;
  int depth[2];

  for (; n; n--) {
    Cobjet *object = *item++;
    // shown, and neither of bits 2 and 3 (their meaning isn't known)
    if (object && (object->m_flags & 0xE) == Cobjet::FLAG_SHOWN) {
      Model *model = object->GetModel();
      if (model) {
        ModelMesh *mesh = model->m_mesh;
        pos = object->m_pos;
        if ((&gFrustum)->Frustum::Contains(&pos, mesh->m_radius,
                                           m_world->m_viewDistance, depth)) {
          object->m_flags |= Cobjet::FLAG_VISIBLE;
        }
      }
    }
  }
}

void CModuleMr3::ScanGround() {
  int count;
  WorldCell **cell;

  // each visible cell's visited mark (m_count's bit 15) cleared
  (&gFrustum)->ScanGround(m_world->m_visA, m_world->m_visB, m_world->m_visC,
                          &m_world->m_countA, &m_world->m_countB,
                          &m_world->m_countC);
  count = m_world->m_countA;
  cell = m_world->m_visA;
  while (count--) {
    (*cell++)->m_count &= 0x7FFF;
  }
  count = m_world->m_countB;
  cell = m_world->m_visB;
  while (count--) {
    (*cell++)->m_count &= 0x7FFF;
  }
  count = m_world->m_countC;
  cell = m_world->m_visC;
  while (count--) {
    (*cell++)->m_count &= 0x7FFF;
  }
}

/* A player's view drawn: the camera's matrix for the frustum, then, by the
 * player's flags, the course's items (in three lists, with their sounds)
 * and the bike's position for the overlay. */
void CModuleMr3::DrawView(int i) {
  u32 flags = (&m_playerFlagWords[0])[i]; // through a pointer: i * 4 + the
                                          // array, as the original adds them
  Matrix view;
  Matrix rotation;

  Singleton<TrackVis>::Get()->SetPlayer(i);
  view = gCamera->m_inverse.RotationY();
  rotation = view;
  {
    Vector3 cameraPos = gCamera->m_pos;

    view.SetTrans(cameraPos);
  }
  gFrustum.Transform(&view);
  if ((flags >> 3) & 1) { // m_playerFlags' b3: the world
    int sp, sp2, j;

    SpadStackCall((void *)&CModuleMr3::ScanGround, this);
    Camera::SetGteMatrix(0, m_viewScale);
    gWorldViews[i].BeginFrame();
    sp = SetSp(SPAD_STACK_TOP_WORLD);
    MarkCells(m_world->m_visA, m_world->m_countA);
    SetSp(sp);
    World::Draw();
    sp2 = SetSp(SPAD_STACK_TOP_WORLD);
    MarkCells(m_world->m_visB, m_world->m_countB);
    for (j = 0; j < m_world->m_countB; j++) {
      gWorldViews[i].AddSector(m_world->m_visB[j], 0);
    }
    MarkCells(m_world->m_visC, m_world->m_countC);
    for (j = 0; j < m_world->m_countC; j++) {
      gWorldViews[i].AddSector(m_world->m_visC[j], 1);
    }
    SetSp(sp2);
    gWorldViews[i].Draw();
  }
  if ((flags >> 1) & 1) { // b1: the backdrop
    Vector3 bikePos;

    ((Cobjet *)m_race->EntryAt(m_playerEntry[i])->m_bike)
        ->GetPosition(&bikePos);
    SpadStackCall((void *)&Backdrop::Draw, m_backdrop, i, 0);
  }
}

void CModuleMr3::InitShadows() {
  int i;
  Vector3 bikePos;
  Vector3 lo;
  Vector3 hi;
  RaceEntry *b = m_race->m_entries;

  for (i = 0; i < RACE_MAX_ENTRIES; b++, i++) {
    if (((u32)b->m_flags >> 6) & 1) {
      /* do/while (0), a workaround (the permuter's): without it GCC
       * hoists &bikePos out of the loop */
      do {
        bikePos = b->m_bike->Cobjet::m_pos;
        b->m_riderShadowOn = 0;
        b->m_shadows.Init(&bikePos, 0x20);
      } while (0);
      b->m_riderShadow.Init(&bikePos, 0x20);
      // the boxes emptied (the highest low corner, the lowest high), then
      // grown by the model's parts: subtree 0 the bike and rider, channel 0
      // and subtrees 1 and 0x15 the bike alone
      b->m_modelLo.vz = 0x7FFFFFFF;
      b->m_modelLo.vy = 0x7FFFFFFF;
      b->m_modelLo.vx = 0x7FFFFFFF;
      b->m_modelHi.vz = 0x80000000;
      b->m_modelHi.vy = 0x80000000;
      b->m_modelHi.vx = 0x80000000;
      b->m_anim.SubtreeBounds(0, &b->m_modelLo, &b->m_modelHi, 1);
      b->m_riderLo.vz = 0x7FFFFFFF;
      b->m_riderLo.vy = 0x7FFFFFFF;
      b->m_riderLo.vx = 0x7FFFFFFF;
      b->m_riderHi.vz = 0x80000000;
      b->m_riderHi.vy = 0x80000000;
      b->m_riderHi.vx = 0x80000000;
      b->m_anim.ChannelBounds(0, &b->m_bikeLo, &b->m_bikeHi, 1);
      b->m_anim.SubtreeBounds(1, &lo, &hi, 1);
      b->m_bikeLo.Min(lo);
      b->m_bikeHi.Max(lo);
      b->m_bikeLo.Min(hi);
      b->m_bikeHi.Max(hi);
      b->m_anim.SubtreeBounds(0x15, &lo, &hi, 1);
      b->m_bikeLo.Min(lo);
      b->m_bikeHi.Max(lo);
      b->m_bikeLo.Min(hi);
      b->m_bikeHi.Max(hi);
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
  Vector3 riderPos;
  Matrix riderFrame;
  u32 *flags;
  int *screen;
  int one;

  i = 0;
  one = 1;
  b = m_race->m_entries;
  for (; i < RACE_MAX_ENTRIES; b++, i++) {
    if (((u32)b->m_flags >> 6) & 1) {
      if (b->m_crashing) {
        if (!b->m_riderShadowOn) {
          {
            long x = b->m_crash.m_riderMatrix.t[0];
            long y = b->m_crash.m_riderMatrix.t[1];
            long z = b->m_crash.m_riderMatrix.t[2];

            b->m_riderShadowOn = one;
            riderPos.vx = x;
            riderPos.vy = y;
            riderPos.vz = z;
          }
          b->m_riderShadow.Place(&riderPos);
        }
        b->Box(&riderFrame, 0x4CC); // padded by 0x4CC
        b->m_shadows.Update(b->m_bike->m_matp, &b->m_bikeLo, &b->m_bikeHi);
        b->m_riderShadow.Update(&riderFrame, &b->m_riderLo, &b->m_riderHi);
      } else {
        b->m_riderShadowOn = 0;
        b->m_shadows.Update(b->m_bike->m_matp, &b->m_modelLo, &b->m_modelHi);
      }
    }
  }
  // the players' screens whose flags' b0 is set
  for (j = 0, screen = m_viewScreen, flags = m_playerFlagWords;
       j < RACE_MAX_PLAYERS; screen++, j++, flags++) {
    if (*flags & 1) {
      Display *display = gDisplay;
      display->SelectScreen(*screen);
      RaceEntry *b = m_race->m_entries;
      int i;

      for (i = 0; i < RACE_MAX_ENTRIES; b++, i++) {
        if (((u32)b->m_flags >> 6) & 1 && !b->m_hidden) {
          b->m_shadows.Draw(j);
          if (b->m_riderShadowOn) {
            b->m_riderShadow.Draw(j);
          }
        }
      }
    }
  }
}

/* A guest: RaceEntry's (its file is raceentry.cpp), between the frame's
 * CModuleMr3 functions, where the original has it; raceentry.cpp is another
 * object, so it stays. */
char *RaceEntry::ModeName(int mode) {
  switch (mode) {
  case MODE_UNUSED:
    return "UNUSED";
  case MODE_NOT_STARTED:
    return "NOTSTARTED";
  case MODE_RUNNING:
    return "RUNNING";
  case MODE_ARRIVED:
    return "ARRIVED";
  case MODE_ELIMINATED:
    return "ELIMINATED";
  }
  return "ERROR";
}

inline int CModuleMr3::FeedAdd(u32 i, const char *text, int ms, int image,
                               int colour, int d) {
  return m_feeds[i]->Add(text, ms, image, colour, 0, SECONDS(0.3), d);
}
int CModuleMr3::Message(const char *text, int ms, u32 i, int kind, int colour,
                        int d) {
  int line = -1;

  if (i < RACE_MAX_PLAYERS && m_feeds[i]) { // the players'
    if (kind >= 0) {
      if (kind < 5) { // s_messageLines'
        line = kind;
      } else {
        line = 4;
      }
    } else {
      line = 0;
    }
    colour &= 0xFFFFFF;
    // The feed's line by reference (passed as s_messageLines[line], GCC
    // builds m_feeds[i]'s address first)
    int &image = s_messageLines[line];
    line = FeedAdd(i, text, ms, image, colour, d);
  }
  return line;
}

// Empty (CModule's is too; never called in the game)
void CModuleMr3::Ignore() {}

// The speed with its lap bonus in a block-local sum, so the product of the
// multiply by 0xB33 shares its register
void CModuleMr3::DrawCrouch(Display *g, int i, int a) {
  int entryIndex;
  Race *race;
  RaceEntry *entry;
  CobjetMotoHumain *bike;
  Screen *screen;
  int rateShown; // a quarter of the crouch's rate
  int crouch;
  int takeoffRate;
  int height; // the gauge's height (4.12)
  int crouchFromTop;
  int scale = FIXED(0.7);
  int x;
  VrmTexture *img;

  if (!g) {
    return;
  }
  entryIndex = m_playerEntry[i];
  race = m_race;
  entry = 0;
  if (entryIndex >= 0) {
    entry = &race->m_entries[entryIndex];
  }
  if (!entry) {
    return;
  }
  bike = (CobjetMotoHumain *)entry->m_bike;
  if (!bike->m_human || !bike->m_motorKind) {
    return;
  }
  screen = g->SelectScreen(m_hudScreen[i]);
  crouch = bike->m_crouch.m_value;
  rateShown = bike->m_crouchRate / 4;
  takeoffRate = bike->m_takeoffCrouchRate / 2;
  m_gaugeFlash[i] -= ONE / 50; // out in 50 frames
  if (m_gaugeFlash[i] < 0) {
    m_gaugeFlash[i] = 0;
  }
  if (takeoffRate != m_gaugeLast[i]) {
    m_gaugeLast[i] = takeoffRate;
    m_gaugeFlash[i] = ONE;
  }
  crouchFromTop = crouch - ONE;
  {
    int toLast = m_gaugeLast[i] - crouchFromTop - rateShown;
    int level = crouch + rateShown;

    level += (m_gaugeFlash[i] * toLast) >> 12;
    height = (level * scale >> 12) + FIXED(0.4);
  }
  gSpriteLevel = 0x80;                   // the sprites' full level
  img = (VrmTexture *)Vrm::s_table[151]; // the gauge's image
  gSpriteMode = 0;
  {
    int right = screen->m_right - 1;

    x = right - (img->m_u1 - img->m_u0);
  }
  if (!i && a) {
    x = screen->m_left;
  }
  img->DrawScaled(VrmTexture::ALIGN_RIGHT | VrmTexture::ALIGN_BOTTOM, x + 0x21,
                  screen->m_top + m_crouchY, ONE, height, 0);
}

/* The race's frame: its state, then (unless paused) the bikes' frame
 * (CModuleMr3::BikesFrame), their paths, the HUD's lines and the cameras, the
 * countdown's sounds, the views. */
int CModuleMr3::Frame() {
  int two = (m_race->m_mode & Race::MODES_TWO_PLAYERS) != 0;
  int ran = 0;
  int placeKind, place; // a bike's place on the track (MotoBase::GetPlace)

  if (!m_replaying) {
    Rumble::s_motorsOn = 1;
  } else {
    Rumble::s_motorsOn = 0;
  }
  gRace = (CModuleMr3 *)gModuleAdding;
  this->CModuleKeep::Frame();
  m_ended = 0;
  EndCrashes();
  SPAD_STACK(SPAD_STACK_TOP);
  FrameBegin();
  SPAD_STACK_END();
  if (!m_ended && !m_paused) {
    m_bikesStep = m_bikesState != 0;
    SPAD_STACK(SPAD_STACK_TOP_HUD);
    gHudVisibleList->Update(0);
    SPAD_STACK_END();
    m_feeds[0]->Update();
    if (m_feeds[1]) {
      m_feeds[1]->Update();
    }
    if (m_reset || (m_steps->m_clockOn)) {
      if (m_race->m_kind != Race::STATE_INTRO) {
        ClockUpdate();
      }
      m_hudRedraw |= m_race->m_hudRedraw || m_reset;
      switch (m_race->m_kind) {
      case Race::STATE_INTRO:
        break;
      case Race::STATE_COUNTDOWN:
        CountdownUpdate();
        break;
      case Race::STATE_RACING:
      case Race::STATE_REPLAYING:
        RacingUpdate();
        break;
      case Race::STATE_OVER:
      case Race::STATE_ENTRY_OUT:
        EndMenu();
        break;
      case Race::STATE_FINISHED:
      case Race::STATE_ENTRY_ARRIVED:
        EndMenuRanked();
        break;
      }
      if ((m_bikesStep = m_bikesStep && m_bikesState)) {
        BikesFrame();
        ran = 1;
        SPAD_STACK(SPAD_STACK_TOP);
        gParticles.Step();
        SPAD_STACK_END();
        if (gGameState.m_mode == GameState::MODE_TRIAL) {
          int i;
          RaceEntry *b;

          for (i = 0, b = m_race->m_entries; i < RACE_MAX_ENTRIES; b++, i++) {
            if (b->m_bits.m_racing &&
                b->m_bits.m_kind == RaceEntry::KIND_PLAYER &&
                b->Checkpoints(this)) {
              b->SetMode(RaceEntry::MODE_ARRIVED);
              if (!m_replaying) {
                m_race->SortPlaces(0);
                {
                  int place = m_race->m_placeOf[i];

                  b->m_place = place;
                }
              }
              EntryFinished(b, i);
            }
          }
        }
        if (m_race->m_mode == Race::MODE_TRAINING_SHADOW) {
          m_script->Update(this);
        }
        ((AnimList *)m_animList)->Update(gTimer.m_gameTime);
        SPAD_STACK(SPAD_STACK_TOP);
        ((Traffic *)m_traffic)->Update(m_track);
        SPAD_STACK_END();
        if (Singleton<RaceGap>::Get()) {
          int k;

          k = two;
          do {
            Singleton<RaceGap>::Get()->Slide(k);
          } while (--k >= 0);
        }
        if (Singleton<TrickMsg>::Get()) {
          int k;

          k = two;
          do {
            RaceEntry *entry = m_race->EntryAt(m_playerEntry[k]);

            Singleton<TrickMsg>::Get()->Update(k, entry);
          } while (--k >= 0);
        }
        if (two) {
          RaceEntry *b = m_race->EntryAt(m_playerEntry[1]);

          if (b) {
            b->m_bike->GetPlace(&placeKind, &place);
            Singleton<TrackVis>::Get()->SetPlayer(1);
            Singleton<TrackVis>::Get()->Follow(place);
          }
        }
        {
          RaceEntry *b = m_race->EntryAt(m_playerEntry[0]);

          if (b) {
            b->m_bike->GetPlace(&placeKind, &place);
            if (placeKind) {
              place = 0;
            }
            Singleton<TrackVis>::Get()->SetPlayer(0);
            Singleton<TrackVis>::Get()->Follow(place);
          }
        }
      }
      {
        int k;

        k = 2; // the first three places' boxes
        do {
          m_pics[k].Mr3Pic::Update();
        } while (--k >= 0);
      }
    }
    {
      Race *race = m_race;
      int clock = race->m_clock;

      // the lights from 5.5 s before the start to 1.5 s after
      if ((race->m_kind >= Race::STATE_COUNTDOWN &&
           race->m_kind <= Race::STATE_RACING)) {
        if (clock < -(SECONDS(5.5) - 1) || !gStartLights.m_img[0]) {
          gStartLights.Init(clock);
        } else if ((u32)(clock + SECONDS(5.5) - 1) < SECONDS(7)) {
          gStartLights.Update(clock);
        }
      }
    }
    if (m_race->m_kind == Race::STATE_INTRO) {
      IntroUpdate();
    }
    SPAD_STACK(SPAD_STACK_TOP);
    m_seqs->Step();
    SPAD_STACK_END();
  }
  SPAD_STACK(SPAD_STACK_TOP);
  FrameRecord();
  SPAD_STACK_END();
  if (!m_ended) {
    if (m_replaying) {
      m_gameMenu->FillResultPages(m_race);
    }
    CamerasUpdate();
    SPAD_STACK(SPAD_STACK_TOP);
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
  Race *race = m_race;
  RaceEntry *entry;
  RaceEntry *end;
  RaceEntry *first;
  int racing;
  int playersRacing;
  int player;

  m_keptMode = race->m_mode;
  m_keptKind = race->m_kind;
  m_keptLaps = race->m_laps;
  racing = 0;
  end = &race->m_entries[0];
  entry = &race->m_entries[RACE_MAX_ENTRIES - 1];
  do {
    if (((u32)entry->m_flags >> 6) & 1) {
      racing++;
    }
  } while (entry-- != end);
  m_racing = racing;
  player = RaceEntry::KIND_PLAYER;
  playersRacing = 0;
  first = &m_race->m_entries[0];
  entry = &m_race->m_entries[RACE_MAX_ENTRIES - 1];
  do {
    if (((u32)entry->m_flags >> 6) & 1 && entry->Kind() == player) {
      playersRacing++;
    }
  } while (entry-- != first);
  m_playersRacing = playersRacing;
  m_screens = (m_race->m_mode & Race::MODES_TWO_PLAYERS) ? 2 : 1;
}

int CModuleMr3::FrameBegin() {
  int i;

  m_paused = gTimer.m_paused;
  m_race->m_hudRedraw = 0;
  m_recordFrame = 0;
  m_bikesStep = 1;
  if (m_reset || (m_steps->m_clockOn)) {
    int replayMs = -1; // the replay's frame time, -1 none
    if (!m_paused && !m_reset) {
      m_recordFrame = 1;
      replayMs = ReplayPlay();
    }
    gTimer.EndFrame(replayMs);
    CanimBase::UpdateGameClock();
  }
  if (m_reset) {
    StartSeqs();
  }
  // From 3, as the original: the fourth word cleared is m_F0's first
  for (i = 3; i >= 0; i--) {
    m_kindSeen[i] = 0;
  }
  // The players' flags as words: b0 cleared and b1-b9 set for the second, b0-b9
  // for the first
  m_playerFlagWords[1] = (m_playerFlagWords[1] & ~1) | 0x3FE;
  m_playerFlagWords[0] |= 0x3FF;
  // m_bit.m_bothGauges (bit 4) set while two players race
  if ((m_race->m_mode & Race::MODES_TWO_PLAYERS) && (m_steps->m_clockOn) &&
      m_race->m_kind != Race::STATE_INTRO) {
    gGameState.m_bits |= 0x10;
  } else {
    gGameState.m_bits &= ~0x10;
  }
  if (m_flagsByte >> 7) { // m_f.m_b7, read unsigned
    (&gFrustum)->ClearCells();
    NextIntroSeq();
  }
  CountEntries();
  return 1;
}

int CModuleMr3::StartSeqs() {
  Seq *seq;

  PlacesLayout();
  for (seq = m_seqs->m_first; seq; seq = seq->m_next) {
    // the mode in a variable of its own: shifted out and compared (read in
    // the if, it's compared masked); those of mode 2 start with the race
    int mode = seq->m_mode;

    if (mode == 2) {
      seq->Start(1, 0, -1);
    }
  }
  if (m_steps->m_seqs[10]) {
    m_steps->m_seqs[10]->Start(1, 1, -1);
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
    for (i = 0; i < RACE_MAX_ENTRIES; b++, i++) {
      if (((u32)b->m_flags >> 6) & 1 && b->m_crashing) {

        b->m_crashing = 0;
        b->m_crashStart = 0;
        b->m_crashDone = 0;
        b->m_putBack = 1;
        b->CrashEnd();
      }
    }
    RaceReset();
    m_restart = 0;
  }
  return 1;
}

/* After the file's strings: the panel images CModuleMr3::FeedAdd is given, by
 * kind (0x800C6804) */
int CModuleMr3::s_messageLines[5] = {0x10, 0x13, 0x12, 0x11, 0x14};

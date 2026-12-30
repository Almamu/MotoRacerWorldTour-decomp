#include "common.h"
#include "langimg/anim.h"
#include "langimg/bike.h"
#include "langimg/bikesound.h"
#include "langimg/cockpit.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/loading.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/particle.h"
#include "langimg/racehud.h"
#include "langimg/racepanel.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/sfx.h"
#include "langimg/skidmark.h"
#include "langimg/spadstack.h"
#include "langimg/sprite.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-33-langimg-chunk32.md). */

/* The file's .data (0x800C675C): a header's colours nothing reads, then a
 * word this file reads with $gp; chunk_33's data follows (one file?) */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int D_800C676C = 0;

void MapMarkersReset(void);
void MapMarkersDraw(Race *r, int a, RaceEntry *b, int s);

int RaceEntry::Checkpoints(CModuleMr3 *o) {
  int n = PassCheckpoint(o);
  int r = 0;

  if (n) {
    m_checkpoint += n;
    n = m_checkpoint;
    if (m_bestCheckpoint < n) {
      m_bestCheckpoint = n;
      ReachCheckpoint(n, o);
    }
    if (PathDone()) {
      r = 1;
    }
  }
  return r;
}

int RaceEntry::PathDone() {
  if (!m_path) {
    return 0;
  }
  return m_checkpoint >= m_path->m_count - 1;
}

void RaceEntry::ReachCheckpoint(int n, CModuleMr3 *o) {
  Race *r = o->m_race;

  if (!(r->m_mode & Race::MODES_TWO_PLAYERS) && m_path) {
    r->m_timeLimit = m_path->m_points[n].m_14[gGameState.m_difficulty];
    SfxPlay(0x45, 0x7F);
  }
}

int RaceEntry::PassCheckpoint(CModuleMr3 *o) {
  int r;
  RacePath *p = m_path;
  Vector3 pos;

  if (!p) {
    return 0;
  }
  r = 0;
  pos = m_bike->m_pos;
  if (m_checkpoint + 1 < p->m_count) {
    RacePathPoint *pt = &p->m_points[m_checkpoint];
    Vector3 next = pt[1].m_pos;
    Vector3 cur = pt->m_pos;
    int ok;

    Vector3 d1 = next - cur;
    d1.vy = 0;
    Vector3 d2 = pos - next;
    d2.vy = 0;
    ok = d2.Dot(d1) > 0;
    if (ok) {
      if (d2.LengthSq() > 0x10000000) {
        ok = 0;
      }
      if (ok) {
        if (m_bike->m_frontColl->m_face->m_surface == 6 &&
            m_checkpoint < m_path->m_count - 2) {
          ok = 0;
        }
        if (ok) {
          m_startPos.Copy(next);
          r = 1;
          if (m_checkpoint < m_path->m_count - 1) {
            m_startAngles = pt[1].m_angles;
          }
          if (gGameState.m_track == 11 && m_checkpoint == 3 &&
              m_playerIndex == 1 && gRace &&
              (gRace->m_race->m_mode & Race::MODES_TWO_PLAYERS)) {
            m_startAngles.vy = 0;
          }
        }
      }
    }
  }
  return r;
}

void RaceEntry::Respawn() {
  CobjetMotoHumain *s = (CobjetMotoHumain *)m_bike;

  if (s && s->m_onSurface6 && s->m_surface6Armed && !PathDone()) {
    if (s->m_surface6Time >= 0x899 ||
        (s->m_surface6Time >= 0x1F5 && !s->m_moveSpeed)) {
      s->PlaceAt(&m_startPos, &m_startAngles);
      if (!m_checkpoint) {
        s->m_surface6Armed = 0;
      }
      m_penaltyOn = 1;
    }
  }
}

void RaceEntry::Penalty(int x) {
  if (gRace->m_race->m_settings->m_discipline ==
      RaceSettings::DISCIPLINE_TRIAL) {
    int on = m_penaltyOn;
    int was = on;

    if (x >= 0xF01) {
      on = 0;
    } else if (x < 0x100) {
      on = 1;
    }
    if (on && !was) {
      m_penalties++;
      gRace->m_race->m_lapTimes[m_playerIndex][0] += 5000;
      if (m_index != -1) {
        HudLayout *p;

        gRacePanel->SetLap(m_index, m_penalties, 0);
        p = gRace->PlayerHudLayout(m_index);
        if (p) {
          HudLabel *q = p->Get(2, 1);

          if (q) {
            q->m_1C.mask = 1;
            q->m_1C.timer = 1000;
            q->m_1C.c1 = 0;
          }
        }
      }
    }
    m_penaltyOn = on;
  }
}

void Mr3Script::Stop(CModuleMr3 *o) {
  EndStep(o);
  m_cur = -1;
}

void Mr3Script::Set(int i, int kind, int a, RaceEntry *b, CobjetMotoHumain *c) {
  Mr3ScriptStep *p = &m_steps[i];

  p->m_kind = kind;
  p->m_length = a;
  p->m_entry = b;
  p->m_bike = c;
}

int Mr3Script::Start(CModuleMr3 *o, int i) {
  int r = 0;
  int n = m_count;

  if (i >= 0) {
    goto test;
  next:
    i++;
  test:
    if (i < n) {
      Mr3ScriptStep *p = &m_steps[i];
      int kind = p->m_kind;

      p->m_left = p->m_length;
      switch (kind) {
      case Mr3ScriptStep::KIND_HIDE_PLACES:
      case Mr3ScriptStep::KIND_WAIT_OVER:
      case Mr3ScriptStep::KIND_WAIT_SEQS:
      case Mr3ScriptStep::KIND_WAIT_HUD:
        r = 1;
        // falls through (with a break, GCC lays the cases out differently)
      case Mr3ScriptStep::KIND_WAIT:
        if (p->m_left >= 0) {
          r = 1;
        }
        break;
      case Mr3ScriptStep::KIND_VICTORY_LAP:
      case Mr3ScriptStep::KIND_AUTOPILOT:
        if (!o->m_replaying && !(o->m_race->m_mode & Race::MODES_GHOST)) {
          Race *rr = o->m_race;
          RaceEntry *b = 0;

          if (rr->m_humanEntries[0] >= 0) {
            b = &((RaceEntry *)rr->m_entries)[rr->m_humanEntries[0]];
          }
          if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED &&
              (!b->m_place || kind == Mr3ScriptStep::KIND_AUTOPILOT) &&
              rr->m_ghostBike) {
            CobjetMotoHumain *nb, *old;

            if (kind == Mr3ScriptStep::KIND_VICTORY_LAP) {
              MusicPlay(14, 0);
            }
            old = (CobjetMotoHumain *)b->m_bike;
            nb = (CobjetMotoHumain *)o->m_race->m_ghostBike;
            p->m_entry = b;
            p->m_bike = (CobjetMotoHumain *)b->m_bike;
            b->m_bike = nb;
            b->m_flags = (b->m_flags & ~0x3E) | 4;
            nb->m_entry = b;
            ((MotoAi *)nb)->Copy((MotoAi *)old, o);
            p->m_left = p->m_length;
            r = 1;
          }
        }
        break;
      case Mr3ScriptStep::KIND_VICTORY_LAP_END: {
        Mr3ScriptStep *q = &m_steps[m_cur];

        if (q->m_kind == Mr3ScriptStep::KIND_VICTORY_LAP) {
          p->m_entry = q->m_entry;
          p->m_bike = q->m_bike;
          p->m_left = p->m_length;
          r = 1;
        }
        break;
      }
      case Mr3ScriptStep::KIND_STOP_BIKES: {
        Race *rr = o->m_race;

        if (!(rr->m_mode & Race::MODES_TWO_PLAYERS)) {
          RaceEntry *b = 0;

          if (rr->m_humanEntries[0] >= 0) {
            b = &((RaceEntry *)rr->m_entries)[rr->m_humanEntries[0]];
          }
          if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
            r = 1;
            o->m_cameras[0]->m_swingState = Camera::SWING_WON;
            o->m_bikesState = 0;
            SfxStopRace();
          }
        }
        break;
      }
      case Mr3ScriptStep::KIND_SEQ:
        r = o->m_seqs->Start(o->m_steps->m_seqs[8], 1, 0, -1) != 0;
        break;
      case Mr3ScriptStep::KIND_NOTHING:
        break;
      }
      if (!r) {
        goto next;
      }
    }
  }
  m_cur = i;
  return r;
}

int Mr3Script::EndStep(CModuleMr3 *o) {
  int r = 0;

  if (m_cur >= 0 && m_cur < m_count) {
    Mr3ScriptStep *p = &m_steps[m_cur];

    r = 1;
    switch (p->m_kind) {
    case Mr3ScriptStep::KIND_WAIT:
    case Mr3ScriptStep::KIND_HIDE_PLACES:
    case Mr3ScriptStep::KIND_VICTORY_LAP:
    case Mr3ScriptStep::KIND_NOTHING:
    case Mr3ScriptStep::KIND_SEQ:
    case Mr3ScriptStep::KIND_WAIT_OVER:
    case Mr3ScriptStep::KIND_WAIT_SEQS:
    case Mr3ScriptStep::KIND_WAIT_HUD:
      break;
    case Mr3ScriptStep::KIND_VICTORY_LAP_END:
    case Mr3ScriptStep::KIND_AUTOPILOT: {
      RaceEntry *b = p->m_entry;
      CobjetMotoHumain *n, *old;

      b->m_flags = (b->m_flags & ~0x3E) | 2;
      n = p->m_bike;
      old = (CobjetMotoHumain *)b->m_bike;
      b->m_bike = n;
      n->m_entry = b;
      // PlaceFrom called with the module in $a2 as well
      ((void (*)(CobjetMotoHumain *, CobjetMotoHumain *,
                 CModuleMr3 *))&CobjetMotoHumain::PlaceFrom)(n, old, o);
      break;
    }
    case Mr3ScriptStep::KIND_STOP_BIKES:
      o->m_bikesState = 1;
      break;
    }
  }
  if (r) {
    gMr3IntroDone = 1;
  }
  return r;
}

// The search is a goto loop: written as a for or a while, GCC copies its first
// test before it.
int Mr3Script::Update(CModuleMr3 *o) {
  int r = 0;

  if (m_cur >= 0 && m_cur < m_count) {
    Mr3ScriptStep *p = &m_steps[m_cur];
    int done = 0;

    r = 1;
    switch (p->m_kind) {
    case Mr3ScriptStep::KIND_WAIT_OVER:
      p->m_left -= gTimer.m_elapsed;
      done = p->m_left < 0 && (o->m_race->m_kind >= Race::STATE_OVER &&
                               o->m_race->m_kind <= Race::STATE_ENTRY_ARRIVED);
      break;
    case Mr3ScriptStep::KIND_WAIT_HUD:
      done = !gHudVisibleList->HasId(3) && !gHudVisibleList->HasId(4);
      break;
    case Mr3ScriptStep::KIND_WAIT_SEQS: {
      Seq *n = o->m_seqs->m_first;
      int found = 0;

      if (n) {
        do {
          // m_state << 30, as below
          if ((u32)(n->m_mode - 5) < 3 && (n->m_state << 30)) {
            found = 1;
            break;
          }
          n = n->m_next;
        } while (n);
      }
      done = !found;
      break;
    }
    case Mr3ScriptStep::KIND_HIDE_PLACES:
      o->HidePlaces();
      done = 1;
      break;
    case Mr3ScriptStep::KIND_VICTORY_LAP_END:
    case Mr3ScriptStep::KIND_AUTOPILOT:
      p->m_left -= gTimer.m_elapsed;
      if (p->m_left < 0) {
        done = 1;
        o->m_bikesState = -1;
        SfxStopRace();
      }
      break;
    case Mr3ScriptStep::KIND_WAIT:
    case Mr3ScriptStep::KIND_VICTORY_LAP:
      p->m_left -= gTimer.m_elapsed;
      if (gReplayIntroSkipFlag || p->m_left < 0) {
        done = 1;
      }
      break;
    case Mr3ScriptStep::KIND_STOP_BIKES:
      if (o->m_cameras[0]->m_swingState == Camera::SWING_NONE) {
        done = 1;
      }
      break;
    case Mr3ScriptStep::KIND_SEQ:
      // m_state << 30: the original tests the two bits with sll; written
      // !m_state, GCC uses andi
      if (!o->m_steps->m_seqs[8] || !(o->m_steps->m_seqs[8]->m_state << 30)) {
        done = 1;
      }
      break;
    case Mr3ScriptStep::KIND_NOTHING:
      break;
    }
    if (done) {
      EndStep(o);
      r = Start(o, m_cur + 1);
    }
    if (!r) {
      o->m_gameMenu->m_keys.m_loopAfter = -1;
    }
  }
  return r;
}

Mr3ScriptStep *Mr3Script::Current() {
  Mr3ScriptStep *p = 0;

  if (m_cur >= 0 && m_cur < m_count) {
    p = &m_steps[m_cur];
  }
  return p;
}

/* The race's draw: the HUD's two sets of lines, then each view's scene
 * (CModuleMr3::DrawView), its sprites, the map, the bikes' names, then the
 * text. The index is the original's store-flag (sltu in the delay slot) when
 * written i = m != 0; with the flag in an if under it, or as m && ..., the jump
 * pass makes both store-flags. Needs -fmove-all-movables (the loop's constants
 * hoisted and spilled into $t0) and the loop's index apart from the blocks'
 * (int j). Two shapes from group D25c give the original's registers and
 * branches:
 * - c is one variable for the first block's 0x100 and the second block's flag.
 * It is then live in the first loop and can't share $s3 with f, takes $s4
 * first, and the 0x200 gets $s3;
 * - the 0x200 is set in both arms of the flag's if. The else arm then isn't
 * empty, so the jump pass keeps the branch (no store-flag) and the j over the
 * arm. reorg fills the bne's slot with the then arm's 0x200 and the j's with
 * the 1. */
// Group X2: no local for o->m_C4, read at each use (12 -> 11 aligned).
int CModuleMr3::Draw() {
  int i;
  int c;

  gRace = (CModuleMr3 *)gModuleAdding;
  this->CModuleKeep::Draw();
  if (gRaceGap && !((s8 *)gRaceGap)[2]) {
    int f;

    if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
      f = -1;
      i = 1;
    } else {
      f = 0x20;
      i = 0;
    }
    c = 0x100; // c, the flag below, is live here: $s4, not f's $s3
    do {
      ((RaceGap *)gRaceGap)
          ->Place(i, f, gDisplay->m_screens.Get(m_hudScreen[i]), c);
    } while (--i >= 0);
  }
  if (gTrickMsg && !((s8 *)gTrickMsg)[0]) {
    int w;

    c = 0;
    {
      int m = m_race->m_mode & Race::MODES_TWO_PLAYERS;

      i = m != 0;
      if (m && gGameState.m_settings.m_splitMode == 1) {
        w = 0x200;
        c = 1;
      } else {
        w = 0x200; // in both arms: the branch and the j, not a store-flag
      }
    }
    do {
      ((TrickMsg *)gTrickMsg)
          ->Place(i, 0x1E, gDisplay->m_screens.Get(m_hudScreen[i]), w, c);
    } while (--i >= 0);
  }
  DrawBikes(gDisplay);
  SpadStackCall((void *)&CModuleMr3::DrawShadows, this);
  gRacePanel->UpdateRow(-1, this);
  {
    int j;
    s8 *sel = m_playerEntry;
    void **grp = (void **)m_feeds;
    int *d4 = m_feedScreen;

    for (j = 0; j < 2; j++, grp++, d4++) {
      Mr3Flags fl = m_playerFlags[j];

      if (fl.b0) {
        Screen *g = gDisplay->SelectScreen(m_viewScreen[j]);
        Camera *s = g->m_camera;

        if (s) {
          UseCamera(s);
          if (fl.b7) {
            gParticles.Draw();
            SPAD_STACK(0x1F800400);
            gSkidMarks->Draw();
            SPAD_STACK_END();
          }
          DrawView(j);
          MarkObjects();
          if (fl.b4 && *m_drawCount > 0) {
            ((CobjetList *)m_objects)->Draw(0, *m_drawCount);
          }
          if (fl.b9 && m_race->m_kind == Race::STATE_RACING) {
            int a;
            Display *sys;

            if (gGameState.m_bits & 7) {
              Race *r;
              RaceEntry *b;
              int n;

              MapMarkersReset();
              b = 0;
              n = sel[j];
              r = m_race;
              if (n >= 0) {
                b = &((RaceEntry *)r->m_entries)[n];
              }
              MapMarkersDraw(r, (int)m_cameras[j], b, r->m_trackKind);
            }
            sys = gDisplay;
            a = 0;
            if (gGameState.m_settings.m_splitMode == 1 &&
                (m_race->m_mode == Race::MODE_FREESTYLE_2P ||
                 m_race->m_mode == Race::MODE_TRIAL_2P)) {
              a = 1;
            }
            DrawCrouch(sys, j, a);
            {
              int kind = m_race->m_settings->m_discipline;

              // not off road (4 is another off-road discipline)
              if (kind != RaceSettings::DISCIPLINE_MOTOCROSS &&
                  kind != RaceSettings::DISCIPLINE_SUPERCROSS && kind != 4 &&
                  kind != RaceSettings::DISCIPLINE_TRIAL &&
                  kind != RaceSettings::DISCIPLINE_FREESTYLE) {
                DrawSlipstream(j);
              }
            }
          }
          if (fl.b2) {
            ((AnimList *)m_animList)->Draw((Camera *)s);
          }
          if (fl.b8) {
            gHudVisibleList->Draw(m_viewScreen[j]);
          }
          if (!m_replaying && fl.b9) {
            DrawViewText(j);
            if (m_race->m_kind < Race::STATE_REPLAYING &&
                !(m_race->m_mode & Race::MODES_TWO_PLAYERS) && m_map) {
              TrackMapDraw(m_map);
            }
          }
          if (fl.b8) {
            gHudVisibleList->Draw(m_hudScreen[j]);
            gHudVisibleList->Draw(*d4);
            ((HudFeed *)*grp)->Draw();
          }
        }
      }
    }
  }
  i = gDisplay->m_screens.m_leadCount - 1;
  do {
    gHudVisibleList->Draw(i);
  } while (--i >= 0);
  DrawText();
  if (m_paused) {
    PauseTextDraw();
  }
  m_hudRedraw = 0;
  // called with the module, as the original passes it
  ((void (*)(CModuleMr3 *))Mr3DrawCheatBits)(this);
  gRace = 0;
  return 1;
}

/* Bit 0 of the debug bits blinks (cleared every 64 frames, set 32 frames
 * later), and its bits 3 to 0 are written into gTextWork as a string of '0's
 * and '1's and drawn. The digit's address is taken before its test, from the
 * text's own name (d, a copy of it, clears the first byte), and the next byte's
 * index is a variable of its own; the call's coordinates are read into locals
 * first.
 */
void Mr3DrawCheatBits(void) {
  if (gGameState.m_cheats & (1 << GameState::CHEAT_DEBUG_BITS)) {
    int c = ++D_800C676C;
    int m;
    int i;

    if (!(c & 0x3F)) {
      gGameState.m_debugBits &= ~1;
    } else if (!(c & 0x1F)) {
      gGameState.m_debugBits |= 1;
    }
    m = 8;
    i = 0;
    {
      char *d = &gTextWork;

      *d = 0;
      while (i < 4) {
        char *p = &(&gTextWork)[i];
        char c = '0';

        if (gGameState.m_debugBits & m) {
          c = '1';
        }
        m >>= 1;
        *p = c;
        {
          int j = i + 1;
          (&gTextWork)[j] = 0;
          i = j;
        }
      }
    }
    gDisplay->SelectScreen(0);
    if (Font::s_colour != 0xFFFF) {
      Font::s_colour = 0xFFFF;
      FontSetColour();
    }
    {
      int x = gScreen->m_left + 0x1E;
      int y = gScreen->m_bottom;

      ((Font *)gVrmTable[19])->Draw(&gTextWork, x, y, 0);
    }
  }
}

/* Each bike's detail level for each player's view (by its distance, 4 when
 * unseen), then the bikes drawn for each view at the level the two views agree
 * on. Compiled, not hand-written (docs/matching/issue-33-langimg-chunk32.md,
 * wave 14): the `sub` is MULSHIFT's, the $t1 saved around each call GCC's
 * caller-save. The views' tables are indexed by j, not stepped through
 * pointers: loop.c's givs are the original's stack slots (group D41). */
void CModuleMr3::DrawBikes(Display *s) {
  int lv[2][5];
  Vector3 w;
  Vector3 t;
  int depth;
  int j;
  int n = m_playerFlags[0].b0 + m_playerFlags[1].b0;

  for (j = 0; j < 2; j++) {
    Camera *p;

    if (m_playerFlags[j].b0 && (p = m_cameras[j])) {
      int i;
      RaceEntry *b = (RaceEntry *)m_race->m_entries;

      for (i = 0; i < 5; b++, i++) {
        if (((u32)b->m_flags >> 6) & 1) {
          int l = 4;
          int old;

          if (i != 1 || m_race->m_mode != Race::MODE_TRAINING_SHADOW ||
              b->m_flagBytes[1] != RaceEntry::MODE_ARRIVED) {
            int hit = m_frustums[j].Frustum::Contains(
                &b->m_bike->m_pos, 0x3000, m_world->m_viewDistance, &depth);

            if (hit || b->m_crashing) {
              int ax, ay, az, mx, dist;
              Vector3 *f = &p->m_pos;

              if (hit) {
                w.Set(b->m_bike->m_pos);
              } else {
                t.Set(*((Vector3 *)b->m_crash.m_riderMatrix.t));
                w.Set(t);
              }
              Vector3 d = w - *f;
              ax = d.vx;
              ay = d.vy;
              az = d.vz;
              if (ax < 0) {
                ax = -ax;
              }
              if (ay < 0) {
                ay = -ay;
              }
              if (az < 0) {
                az = -az;
              }
              mx = ax;
              if (mx < ay) {
                mx = ay;
              }
              if (mx < az) {
                mx = az;
              }
              dist = MULSHIFT((mx * 2 + ax + ay + az) / 3,
                              gFrustum.m_distScale * 16, 12);
              if (dist < 0xC000) {
                l = 2;
                if (n == 1) {
                  l = 3;
                }
              } else if (dist < 0xF000) {
                l = 2;
              } else if (dist < 0x1E000) {
                l = 1;
              } else {
                l = 0;
              }
              // The kind as shifts, not m_f.m_kind: GCC folds the bitfield's
              // == 1 into andi 0x3E and a compare with 2
              if ((m_race->m_kind == Race::STATE_REPLAYING &&
                   (int)(b->m_flags << 26) >> 27 == RaceEntry::KIND_PLAYER) ||
                  b->m_crashing ||
                  (n == 1 && gGameState.m_mode == GameState::MODE_FREESTYLE)) {
                l = 3;
              }
            }
          }
          old = b->m_lod[j];
          if (l >= old) {
            b->m_lod[j] = l;
            lv[j][i] = l;
          } else {
            b->m_lod[j] = l;
            lv[j][i] = old;
          }
        }
      }
    }
  }
  {
    Screen *obj = 0;
    int key = -1;
    int i;
    RaceEntry *b;

    m_drawnCount = 0;
    b = (RaceEntry *)m_race->m_entries;
    for (i = 0; i < 5; b++, i++) {
      if (((u32)b->m_flags >> 6) & 1) {
        void *prev = 0;

        for (j = 0; j < 2; j++) {
          if (m_playerFlags[j].b0) {
            void *mdl;

            if (key != m_viewScreen[j]) {
              key = m_viewScreen[j];
              obj = s->SelectScreen(key);
            }
            mdl = obj->m_camera;
            if (mdl) {
              int z;

              UseCamera(m_cameras[j]);
              if (j != 0 && (u32)(lv[j - 1][i] - 2) >= 2) {
                prev = 0;
              }
              z = b->m_hidden == 0;
              if (b->m_index == j) {
                if ((u32)(m_camMode[j] - CAM_EYE) < 2) { // CAM_EYE or CAM_REAR
                  goto next;
                }
                if (b->m_cockpitView) {
                  ((Cockpit *)b->m_cockpit)->Draw(b, (Camera *)mdl);
                  BikeDraw(i, b, (Matrix *)mdl, (int)prev, 3, 0);
                  goto next;
                }
              }
              if (lv[j][i] != 4) {
                BikeDraw(i, b, (Matrix *)mdl, (int)prev, lv[j][i], z);
              }
            next:
              prev = mdl;
              m_drawnCount += b->m_anim.m_drawn;
            }
          }
        }
      }
    }
  }
}

// The text's mode and colours. The font is read into a local between the
// colour's stores, through an unsized alias: GCC then loads it after the second
// store, as the original.
void CModuleMr3::DrawText() {
  int t;
  Screen *g = gDisplay->SelectScreen(10);

  if (Font::s_mode != 8 || Font::s_grey != 0) {
    Font::s_mode = 8;
    Font::s_grey = 0;
    FontSetColour();
  }
  if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE ||
      gGameState.m_mode == GameState::MODE_FREESTYLE ||
      m_race->m_mode == Race::MODE_TRIAL) {
    DrawTimeLeft();
  }
  if (m_replaying) {
    int f;

    gSpriteMode = 4;
    gSpriteColour = 0xFFFFFF;
    f = (int)gVrmTable[21];
    gSpriteLevel = 0x80;
    ((VrmTexture *)f)->Draw(0x20, g->m_right, g->m_top);
  }
  t = -(m_00 & 1);
  if (t && (u32)(m_race->m_clock + 5499) < 7000 && gStartLights.m_img[0]) {
    gStartLights.Draw();
  }
  if ((gGameState.m_bits >> 4) & 1) {
    ProgressGaugeDraw(this, gDisplay);
  }
}

void CModuleMr3::DrawTimeLeft() {
  Race *r = m_race;

  if (r->m_kind == Race::STATE_RACING) {
    int f = -1;

    if (r->m_timeLimit < 2000) {
      f = 2;
    } else if (r->m_timeLimit < 5000) {
      f = 4;
    } else if (r->m_timeLimit < 10000) {
      f = 8;
    }
    if (m_frames & f) {
      int x, y, w;

      if (Font::s_mode != 8 || Font::s_grey != 0x80) {
        Font::s_mode = 8;
        Font::s_grey = 0x80;
        FontSetColour();
        r = m_race;
      }
      y = 0x10;
      x = gScreen->m_top;
      if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
        x += 0x1C;
      }
      if ((r->m_mode & Race::MODES_TWO_PLAYERS) &&
          !gGameState.m_settings.m_splitMode) {
        x = gScreen->m_cy;
        y = 0x110;
      }
      Font::s_flags = y;
      w = gScreen->m_cx;
      {
        // The font read through a pointer: as the plain global GCC loads it
        // before gRacePanel, the original after (the permuter's find).
        gRaceFont0[3]->Draw(gRacePanel->m_lapTime, w, x, 0);
      }
    }
  }
}

HudLayout *CModuleMr3::PlayerHudLayout(int i) {
  Race *r = m_race;
  int k = m_playerEntry[i];
  RaceEntry *b = 0;

  if (k >= 0) {
    b = &((RaceEntry *)r->m_entries)[k];
  }
  if (r->m_mode & Race::MODES_TWO_PLAYERS) {
    int v;

    if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
      v = Race::STATE_ENTRY_ARRIVED;
    } else if (b->m_flagBytes[1] == RaceEntry::MODE_ELIMINATED) {
      v = Race::STATE_ENTRY_OUT;
    } else {
      v = r->m_kind;
    }
    return gHudLayouts->Find(r->m_mode, v, i);
  }
  return gHudLayouts->Find(r->m_mode, r->m_kind, i);
}

void CModuleMr3::DrawViewText(int i) {
  Race *r;
  int n, m;
  RaceEntry *b;
  HudLayout *sp;
  int k;

  if (Font::s_mode != 8 || Font::s_grey != 0) {
    Font::s_mode = 8;
    Font::s_grey = 0;
    FontSetColour();
  }
  gDisplay->SelectScreen(m_hudScreen[i]);
  for (k = 2; k >= 0; k--) {
    if (m_pics[k].m_owner == m_hudScreen[i] && m_pics[k].m_box.vz > 0 &&
        m_pics[k].m_box.pad > 0) {
      m_pics[k].Draw();
    }
  }
  r = m_race;
  n = m_playerEntry[i];
  b = 0;
  if (n >= 0) {
    b = &((RaceEntry *)r->m_entries)[n];
  }
  if (!HudContextSet((int)r, (int)b, n, (int)gScreen, i, m_frames)) {
    return;
  }
  sp = PlayerHudLayout(i);
  if (sp) {
    int t, t0, t1;
    int f;

    sp->m_shown = sp->m_shown0;
    t = gTimer.m_now.m_t;
    t0 = m_race->m_topSpeedTime[i];
    t1 = m_race->m_topSpeedShown[i];
    if (t0 != -1 && t1 == -1 && t - t0 > 500 &&
        gRacePanel->SetTopSpeed((RaceEntry *)(void *)b)) {
      HudLabel *q = sp->Get(11, 1);

      if (q) {
        q->m_1C.mask = 2;
        q->m_1C.timer = 500;
        q->m_1C.c1 = 0;
      }
      m_race->m_topSpeedShown[i] = t;
      m_hudRedraw = 1;
    }
    gRacePanel->UpdateRow(i, this);
    f = sp->m_shown;
    if (!*(s8 *)gRacePanel->m_best) {
      f &= ~1;
      f &= ~2;
    } else {
      f |= 3;
    }
    if (m_race->m_settings->m_discipline != RaceSettings::DISCIPLINE_DRAGSTER ||
        !gRacePanel->m_topSpeed[i].m_first) {
      f &= ~0x200;
      f &= ~0x400;
      f &= ~0x800;
    } else {
      f |= 0xE00;
    }
    sp->m_shown = f;
    sp->Draw(0, 16, !m_hudRedraw);
    if ((Font::s_primColour & 0xFFFFFF) != Font::s_colour) {
      Font::s_colour = Font::s_primColour & 0xFFFFFF;
      FontSetColour();
    }
    ShowDashboard(i, sp);
  }
  if (gRaceGap) {
    ((RaceGap *)gRaceGap)->Draw(i);
  }
  if (gGameState.m_mode == GameState::MODE_FREESTYLE &&
      (m_race->m_kind == Race::STATE_RACING ||
       m_race->m_kind == Race::STATE_REPLAYING)) {
    gRacePanel->SetLapTime(m_race);
    DrawPoints(i, b);
  } else if (gGameState.m_mode == GameState::MODE_TRIAL &&
             m_race->m_kind == Race::STATE_RACING) {
    MarkNextPoint(i);
  }
  if (m_race->m_mode == Race::MODE_TRIAL_2P &&
      (m = gGameState.m_settings.m_splitMode) == 1) {
    HudLabel *q = sp->Get(8, 0);

    if (q) {
      if (i == m) {
        q->m_14.z1 = 0;
        q->m_18.ax = 0;
      } else {
        q->m_14.z1 = 0x20;
        q->m_18.ax = 0x20;
      }
      q->m_0C.fl = 1;
    }
  }
  HudContextClear();
}

/* The file's .sbss (0x800CB368-0x800CB3A0; docs/data_map.md, ".bss"): the start
 * lights, which raceframe steps too. */
StartLights gStartLights;

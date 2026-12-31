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
#include "mulshift.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-33-langimg-chunk32.md). */

/* The file's .data (0x800C675C): a header's colours nothing reads, then a
 * word this file reads with $gp; chunk_33's data follows (one file?) */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int gCheatBitsCounter = 0;

int RaceEntry::Checkpoints(CModuleMr3 *o) {
  int passed = PassCheckpoint(o);
  int done = 0;

  if (passed) {
    m_checkpoint += passed;
    passed = m_checkpoint;
    if (m_bestCheckpoint < passed) {
      m_bestCheckpoint = passed;
      ReachCheckpoint(passed, o);
    }
    if (PathDone()) {
      done = 1;
    }
  }
  return done;
}

int RaceEntry::PathDone() {
  if (!m_path) {
    return 0;
  }
  return m_checkpoint >= m_path->m_count - 1;
}

void RaceEntry::ReachCheckpoint(int n, CModuleMr3 *o) {
  Race *race = o->m_race;

  if (!(race->m_mode & Race::MODES_TWO_PLAYERS) && m_path) {
    race->m_timeLimit =
        m_path->m_points[n].m_timeLimits[gGameState.m_difficulty];
    Sfx::Play(Sfx::SOUND_CHECKPOINT, SFX_VOLUME_MAX);
  }
}

int RaceEntry::PassCheckpoint(CModuleMr3 *o) {
  int passed;
  RacePath *path = m_path;
  Vector3 pos;

  if (!path) {
    return 0;
  }
  passed = 0;
  pos = m_bike->m_pos;
  if (m_checkpoint + 1 < path->m_count) {
    RacePathPoint *point = &path->m_points[m_checkpoint];
    Vector3 next = point[1].m_pos;
    Vector3 cur = point->m_pos;
    int ok;

    // past the next point's line across the way to it (in x and z), within
    // 0x4000 of it, and not on surface 6 (the one Respawn puts it back from)
    // but at the last point
    Vector3 way = next - cur;
    way.vy = 0;
    Vector3 past = pos - next;
    past.vy = 0;
    ok = past.Dot(way) > 0;
    if (ok) {
      if (past.LengthSq() > 0x4000 * 0x4000) {
        ok = 0;
      }
      if (ok) {
        if (m_bike->m_frontColl->m_face->m_surface ==
                CollFace::SURFACE_SHADED &&
            m_checkpoint < m_path->m_count - 2) {
          ok = 0;
        }
        if (ok) {
          m_startPos.Copy(next);
          passed = 1;
          if (m_checkpoint < m_path->m_count - 1) {
            m_startAngles = point[1].m_angles;
          }
          // track 11's fourth point faces the second player the other way
          if (gGameState.m_track == 11 && m_checkpoint == 3 &&
              m_playerIndex == 1 && gRace &&
              (gRace->m_race->m_mode & Race::MODES_TWO_PLAYERS)) {
            m_startAngles.vy = 0;
          }
        }
      }
    }
  }
  return passed;
}

void RaceEntry::Respawn() {
  CobjetMotoHumain *bike = (CobjetMotoHumain *)m_bike;

  if (bike && bike->m_onRunEnd && bike->m_runEndArmed && !PathDone()) {
    // too long on it, or stopped on it
    if (bike->m_runEndTime > SECONDS(2.2) ||
        (bike->m_runEndTime > SECONDS(0.5) && !bike->m_moveSpeed)) {
      bike->PlaceAt(&m_startPos, &m_startAngles);
      if (!m_checkpoint) {
        bike->m_runEndArmed = 0;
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

    // off the zone past 0xF00, in it again under 0x100
    if (x > 0xF00) {
      on = 0;
    } else if (x < 0x100) {
      on = 1;
    }
    if (on && !was) {
      m_penalties++;
      gRace->m_race->m_lapTimes[m_playerIndex][0] += SECONDS(5);
      if (m_index != -1) {
        HudLayout *layout;

        RacePanel::Get()->SetLap(m_index, m_penalties, 0);
        layout = gRace->PlayerHudLayout(m_index);
        if (layout) {
          HudLabel *label = layout->Get(2, 1); // the penalties'

          if (label) {
            label->m_timing.mask = 1;
            label->m_timing.timer = SECONDS(1);
            label->m_timing.c1 = 0;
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

void Mr3Script::Set(int i, int kind, int length, RaceEntry *b,
                    CobjetMotoHumain *c) {
  Mr3ScriptStep *step = &m_steps[i];

  step->m_kind = kind;
  step->m_length = length;
  step->m_entry = b;
  step->m_bike = c;
}

int Mr3Script::Start(CModuleMr3 *o, int i) {
  int started = 0;
  int n = m_count;

  if (i >= 0) {
    goto test;
  next:
    i++;
  test:
    if (i < n) {
      Mr3ScriptStep *step = &m_steps[i];
      int kind = step->m_kind;

      step->m_left = step->m_length;
      switch (kind) {
      case Mr3ScriptStep::KIND_HIDE_PLACES:
      case Mr3ScriptStep::KIND_WAIT_OVER:
      case Mr3ScriptStep::KIND_WAIT_SEQS:
      case Mr3ScriptStep::KIND_WAIT_HUD:
        started = 1;
        // falls through (with a break, GCC lays the cases out differently)
      case Mr3ScriptStep::KIND_WAIT:
        if (step->m_left >= 0) {
          started = 1;
        }
        break;
      case Mr3ScriptStep::KIND_VICTORY_LAP:
      case Mr3ScriptStep::KIND_AUTOPILOT:
        if (!o->m_replaying && !(o->m_race->m_mode & Race::MODES_GHOST)) {
          Race *race = o->m_race;
          RaceEntry *b = 0;

          if (race->m_humanEntries[0] >= 0) {
            b = &race->m_entries[race->m_humanEntries[0]];
          }
          if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED &&
              (!b->m_place || kind == Mr3ScriptStep::KIND_AUTOPILOT) &&
              race->m_ghostBike) {
            CobjetMotoHumain *aiBike, *old;

            if (kind == Mr3ScriptStep::KIND_VICTORY_LAP) {
              Music::Play(14, 0); // the victory's, the CD's track 15
            }
            old = (CobjetMotoHumain *)b->m_bike;
            aiBike = (CobjetMotoHumain *)o->m_race->m_ghostBike;
            step->m_entry = b;
            step->m_bike = (CobjetMotoHumain *)b->m_bike;
            b->m_bike = aiBike;
            // m_bits.m_kind (bits 1-5) set to the AI's
            b->m_flags = (b->m_flags & ~0x3E) | RaceEntry::KIND_AI << 1;
            aiBike->m_entry = b;
            ((MotoAi *)aiBike)->Copy((MotoAi *)old, o);
            step->m_left = step->m_length;
            started = 1;
          }
        }
        break;
      case Mr3ScriptStep::KIND_VICTORY_LAP_END: {
        Mr3ScriptStep *current = &m_steps[m_cur];

        if (current->m_kind == Mr3ScriptStep::KIND_VICTORY_LAP) {
          step->m_entry = current->m_entry;
          step->m_bike = current->m_bike;
          step->m_left = step->m_length;
          started = 1;
        }
        break;
      }
      case Mr3ScriptStep::KIND_STOP_BIKES: {
        Race *race = o->m_race;

        if (!(race->m_mode & Race::MODES_TWO_PLAYERS)) {
          RaceEntry *b = 0;

          if (race->m_humanEntries[0] >= 0) {
            b = &race->m_entries[race->m_humanEntries[0]];
          }
          if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
            started = 1;
            o->m_cameras[0]->m_swingState = Camera::SWING_WON;
            o->m_bikesState = 0;
            Sfx::StopRace();
          }
        }
        break;
      }
      case Mr3ScriptStep::KIND_SEQ:
        started = o->m_seqs->Start(o->m_steps->m_seqs[8], 1, 0, -1) != 0;
        break;
      case Mr3ScriptStep::KIND_NOTHING:
        break;
      }
      if (!started) {
        goto next;
      }
    }
  }
  m_cur = i;
  return started;
}

int Mr3Script::EndStep(CModuleMr3 *o) {
  int ended = 0;

  if (m_cur >= 0 && m_cur < m_count) {
    Mr3ScriptStep *step = &m_steps[m_cur];

    ended = 1;
    switch (step->m_kind) {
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
      RaceEntry *b = step->m_entry;
      CobjetMotoHumain *playerBike, *old;

      // m_bits.m_kind back to the player's
      b->m_flags = (b->m_flags & ~0x3E) | RaceEntry::KIND_PLAYER << 1;
      playerBike = step->m_bike;
      old = (CobjetMotoHumain *)b->m_bike;
      b->m_bike = playerBike;
      playerBike->m_entry = b;
      // PlaceFrom called with the module in $a2 as well
      ((void (*)(CobjetMotoHumain *, CobjetMotoHumain *,
                 CModuleMr3 *))&CobjetMotoHumain::PlaceFrom)(playerBike, old,
                                                             o);
      break;
    }
    case Mr3ScriptStep::KIND_STOP_BIKES:
      o->m_bikesState = 1;
      break;
    }
  }
  if (ended) {
    CModuleMr3::s_introDone = 1;
  }
  return ended;
}

// The search is a goto loop: written as a for or a while, GCC copies its first
// test before it.
int Mr3Script::Update(CModuleMr3 *o) {
  int running = 0;

  if (m_cur >= 0 && m_cur < m_count) {
    Mr3ScriptStep *step = &m_steps[m_cur];
    int done = 0;

    running = 1;
    switch (step->m_kind) {
    case Mr3ScriptStep::KIND_WAIT_OVER:
      step->m_left -= gTimer.m_elapsed;
      done =
          step->m_left < 0 && (o->m_race->m_kind >= Race::STATE_OVER &&
                               o->m_race->m_kind <= Race::STATE_ENTRY_ARRIVED);
      break;
    case Mr3ScriptStep::KIND_WAIT_HUD:
      // the players' texts (ShowFinish's ids, 3 + the player)
      done = !gHudVisibleList->HasId(3) && !gHudVisibleList->HasId(4);
      break;
    case Mr3ScriptStep::KIND_WAIT_SEQS: {
      Seq *seq = o->m_seqs->m_first;
      int found = 0;

      if (seq) {
        do {
          // those of modes 5 to 7 still running; m_state << 30, as below
          if ((u32)(seq->m_mode - 5) < 3 && (seq->m_state << 30)) {
            found = 1;
            break;
          }
          seq = seq->m_next;
        } while (seq);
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
      step->m_left -= gTimer.m_elapsed;
      if (step->m_left < 0) {
        done = 1;
        o->m_bikesState = -1;
        Sfx::StopRace();
      }
      break;
    case Mr3ScriptStep::KIND_WAIT:
    case Mr3ScriptStep::KIND_VICTORY_LAP:
      step->m_left -= gTimer.m_elapsed;
      if (gReplayIntroSkipFlag || step->m_left < 0) {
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
      running = Start(o, m_cur + 1);
    }
    if (!running) {
      o->m_gameMenu->m_keys.m_loopAfter = -1;
    }
  }
  return running;
}

Mr3ScriptStep *Mr3Script::Current() {
  Mr3ScriptStep *step = 0;

  if (m_cur >= 0 && m_cur < m_count) {
    step = &m_steps[m_cur];
  }
  return step;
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
  if (RaceGap::Get() && !RaceGap::Get()->m_placed[0]) {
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
      Screen *screen = gDisplay->m_screens.Get(m_hudScreen[i]);

      RaceGap::Get()->Place(i, f, screen, c);
    } while (--i >= 0);
  }
  if (TrickMsg::Get() && !TrickMsg::Get()->m_placed[0]) {
    int w;

    c = 0;
    {
      int two = m_race->m_mode & Race::MODES_TWO_PLAYERS;

      i = two != 0;
      if (two && gGameState.m_settings.m_splitMode == 1) {
        w = 0x200;
        c = 1;
      } else {
        w = 0x200; // in both arms: the branch and the j, not a store-flag
      }
    }
    do {
      Screen *screen = gDisplay->m_screens.Get(m_hudScreen[i]);

      TrickMsg::Get()->Place(i, 0x1E, screen, w, c);
    } while (--i >= 0);
  }
  DrawBikes(gDisplay);
  SpadStackCall((void *)&CModuleMr3::DrawShadows, this);
  RacePanel::Get()->UpdateRow(-1, this);
  {
    int j;
    s8 *sel = m_playerEntry;
    void **grp = (void **)m_feeds;
    int *d4 = m_feedScreen;

    for (j = 0; j < RACE_MAX_PLAYERS; j++, grp++, d4++) {
      Mr3Flags fl = m_playerFlags[j];

      // the flags' bits pick what's drawn: b0 the view, b7 the particles and
      // skid marks, b4 the objects, b9 the map's markers, gauges and texts,
      // b2 the animations, b8 the HUD
      if (fl.b0) {
        Screen *screen = gDisplay->SelectScreen(m_viewScreen[j]);
        Camera *s = screen->m_camera;

        if (s) {
          UseCamera(s);
          if (fl.b7) {
            gParticles.Draw();
            SPAD_STACK(0x1F800400);
            SkidMarks::Get()->Draw();
            SPAD_STACK_END();
          }
          DrawView(j);
          MarkObjects();
          if (fl.b4 && *m_drawCount > 0) {
            m_objects->Draw(0, *m_drawCount);
          }
          if (fl.b9 && m_race->m_kind == Race::STATE_RACING) {
            int left;
            Display *display;

            // m_bit's three marker bits (m_markersSides to m_markersOnScreen)
            if (gGameState.m_bits & 7) {
              Race *race;
              RaceEntry *entry;
              int entryIndex;

              MapMarker::Reset();
              entry = 0;
              entryIndex = sel[j];
              race = m_race;
              if (entryIndex >= 0) {
                entry = &race->m_entries[entryIndex];
              }
              MapMarker::Draw(race, m_cameras[j], entry, race->m_trackKind);
            }
            display = gDisplay;
            left = 0; // the first player's gauge at its screen's left
            if (gGameState.m_settings.m_splitMode == 1 &&
                (m_race->m_mode == Race::MODE_FREESTYLE_2P ||
                 m_race->m_mode == Race::MODE_TRIAL_2P)) {
              left = 1;
            }
            DrawCrouch(display, j, left);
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
              m_map->Draw();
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
    CModuleMr3::DrawPauseText();
  }
  m_hudRedraw = 0;
  // called with the module, as the original passes it
  DrawCheatBits();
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
void CModuleMr3::DrawCheatBits() {
  if (gGameState.m_cheats & (1 << GameState::CHEAT_DEBUG_BITS)) {
    int frame = ++gCheatBitsCounter;
    int bit;
    int i;

    if (!(frame & 0x3F)) {
      gGameState.m_debugBits &= ~1;
    } else if (!(frame & 0x1F)) {
      gGameState.m_debugBits |= 1;
    }
    bit = 8; // bits 3 to 0
    i = 0;
    {
      char *text = gTextWork;

      *text = 0;
      while (i < 4) {
        char *digit = &(gTextWork)[i];
        char c = '0';

        if (gGameState.m_debugBits & bit) {
          c = '1';
        }
        bit >>= 1;
        *digit = c;
        {
          int j = i + 1;
          (gTextWork)[j] = 0;
          i = j;
        }
      }
    }
    gDisplay->SelectScreen(0);
    if (Font::s_colour != RGB(0xFF, 0xFF, 0)) { // yellow
      Font::s_colour = RGB(0xFF, 0xFF, 0);
      Font::SetColour();
    }
    {
      int x = gScreen->m_left + 0x1E;
      int y = gScreen->m_bottom;

      ((Font *)Vrm::s_table[19])->Draw(gTextWork, x, y, 0);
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
  // by view and entry: the detail its bike is drawn at (0 the least, 3 the
  // most), 4 not drawn
  int lv[2][RACE_MAX_ENTRIES];
  Vector3 w;
  Vector3 t;
  int depth;
  int j;
  int views = m_playerFlags[0].b0 + m_playerFlags[1].b0;

  for (j = 0; j < RACE_MAX_PLAYERS; j++) {
    Camera *p;

    if (m_playerFlags[j].b0 && (p = m_cameras[j])) {
      int i;
      RaceEntry *b = m_race->m_entries;

      for (i = 0; i < RACE_MAX_ENTRIES; b++, i++) {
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
                t.Set(*b->m_crash.m_riderMatrix.Trans());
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
                if (views == 1) {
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
                   b->Kind() == RaceEntry::KIND_PLAYER) ||
                  b->m_crashing ||
                  (views == 1 &&
                   gGameState.m_mode == GameState::MODE_FREESTYLE)) {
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
    b = m_race->m_entries;
    for (i = 0; i < RACE_MAX_ENTRIES; b++, i++) {
      if (((u32)b->m_flags >> 6) & 1) {
        Camera *prev = 0;

        for (j = 0; j < RACE_MAX_PLAYERS; j++) {
          if (m_playerFlags[j].b0) {
            Camera *mdl;

            if (key != m_viewScreen[j]) {
              key = m_viewScreen[j];
              obj = s->SelectScreen(key);
            }
            mdl = obj->m_camera;
            if (mdl) {
              int z;

              UseCamera(m_cameras[j]);
              // the first view's model reused only at details 2 and 3
              if (j != 0 && (u32)(lv[j - 1][i] - 2) >= 2) {
                prev = 0;
              }
              z = b->m_hidden == 0;
              if (b->m_index == j) {
                if ((u32)(m_camMode[j] - CAM_EYE) < 2) { // CAM_EYE or CAM_REAR
                  goto next;
                }
                if (b->m_cockpitView) {
                  ((Cockpit *)b->m_cockpit)->Draw(b, mdl);
                  BikeDraw(i, b, mdl, prev, 3, 0);
                  goto next;
                }
              }
              if (lv[j][i] != 4) {
                BikeDraw(i, b, mdl, prev, lv[j][i], z);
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
  int lightsOn;
  Screen *screen = gDisplay->SelectScreen(10); // the whole display's

  if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey != 0) {
    Font::s_mode = Font::MODE_COLOUR;
    Font::s_grey = 0;
    Font::SetColour();
  }
  if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE ||
      gGameState.m_mode == GameState::MODE_FREESTYLE ||
      m_race->m_mode == Race::MODE_TRIAL) {
    DrawTimeLeft();
  }
  if (m_replaying) {
    int image;

    gSpriteMode = 4;
    gSpriteColour.m_word = RGB(0xFF, 0xFF, 0xFF);
    image = (int)Vrm::s_table[21]; // the replay's sign
    gSpriteLevel = 0x80;           // the sprites' full level
    ((VrmTexture *)image)
        ->Draw(VrmTexture::ALIGN_RIGHT, screen->m_right, screen->m_top);
  }
  lightsOn = -(m_flags & 1);
  // the start's lights from 5.5 s before the start to 1.5 s after
  if (lightsOn && (u32)(m_race->m_clock + SECONDS(5.5) - 1) < SECONDS(7) &&
      gStartLights.m_img[0]) {
    gStartLights.Draw();
  }
  if ((gGameState.m_bits >> 4) & 1) { // m_bit.m_bothGauges
    ProgressGaugeDraw(gDisplay);
  }
}

void CModuleMr3::DrawTimeLeft() {
  Race *race = m_race;

  if (race->m_kind == Race::STATE_RACING) {
    int blink = -1; // the frames' bit it's shown on: faster as time runs out

    if (race->m_timeLimit < SECONDS(2)) {
      blink = 2;
    } else if (race->m_timeLimit < SECONDS(5)) {
      blink = 4;
    } else if (race->m_timeLimit < SECONDS(10)) {
      blink = 8;
    }
    if (m_frames & blink) {
      int y, flags, x;

      if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey != 0x80) {
        Font::s_mode = Font::MODE_COLOUR;
        Font::s_grey = 0x80;
        Font::SetColour();
        race = m_race;
      }
      flags = Font::ANCHOR_X_MIDDLE;
      y = gScreen->m_top;
      if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
        y += 0x1C;
      }
      if ((race->m_mode & Race::MODES_TWO_PLAYERS) &&
          !gGameState.m_settings.m_splitMode) {
        y = gScreen->m_cy;
        flags = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
      }
      Font::s_flags = flags;
      x = gScreen->m_cx;
      {
        // The font read through a pointer: as the plain global GCC loads it
        // before RacePanel::Get(), the original after (the permuter's find).
        gRaceFont0[3]->Draw(RacePanel::Get()->m_lapTime, x, y, 0);
      }
    }
  }
}

HudLayout *CModuleMr3::PlayerHudLayout(int i) {
  Race *race = m_race;
  int entryIndex = m_playerEntry[i];
  RaceEntry *entry = 0;

  if (entryIndex >= 0) {
    entry = &race->m_entries[entryIndex];
  }
  if (race->m_mode & Race::MODES_TWO_PLAYERS) {
    int state;

    if (entry->m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
      state = Race::STATE_ENTRY_ARRIVED;
    } else if (entry->m_flagBytes[1] == RaceEntry::MODE_ELIMINATED) {
      state = Race::STATE_ENTRY_OUT;
    } else {
      state = race->m_kind;
    }
    return gHudLayouts->Find(race->m_mode, state, i);
  }
  return gHudLayouts->Find(race->m_mode, race->m_kind, i);
}

void CModuleMr3::DrawViewText(int i) {
  Race *race;
  int entryIndex, split;
  RaceEntry *entry;
  HudLayout *layout;
  int k;

  if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey != 0) {
    Font::s_mode = Font::MODE_COLOUR;
    Font::s_grey = 0;
    Font::SetColour();
  }
  gDisplay->SelectScreen(m_hudScreen[i]);
  for (k = 2; k >= 0; k--) { // the first three places' boxes
    if (m_pics[k].m_owner == m_hudScreen[i] && m_pics[k].m_box.vz > 0 &&
        m_pics[k].m_box.pad > 0) {
      m_pics[k].Draw();
    }
  }
  race = m_race;
  entryIndex = m_playerEntry[i];
  entry = 0;
  if (entryIndex >= 0) {
    entry = &race->m_entries[entryIndex];
  }
  if (!HudContext::Set(race, entry, entryIndex, gScreen, i, m_frames)) {
    return;
  }
  layout = PlayerHudLayout(i);
  if (layout) {
    int now, risen, shown;
    int labels; // the labels shown, a bit each

    layout->m_shown = layout->m_shown0;
    now = gTimer.m_now.m_t;
    risen = m_race->m_topSpeedTime[i];
    shown = m_race->m_topSpeedShown[i];
    if (risen != -1 && shown == -1 && now - risen > SECONDS(0.5) &&
        RacePanel::Get()->SetTopSpeed(entry)) {
      HudLabel *label = layout->Get(11, 1); // the top speed's

      if (label) {
        label->m_timing.mask = 2;
        label->m_timing.timer = SECONDS(0.5);
        label->m_timing.c1 = 0;
      }
      m_race->m_topSpeedShown[i] = now;
      m_hudRedraw = 1;
    }
    RacePanel::Get()->UpdateRow(i, this);
    labels = layout->m_shown;
    // labels 0 and 1 the best lap's, 9 to 11 the dragster's top speed
    if (!*(s8 *)RacePanel::Get()->m_best) {
      labels &= ~1;
      labels &= ~2;
    } else {
      labels |= 3;
    }
    if (m_race->m_settings->m_discipline != RaceSettings::DISCIPLINE_DRAGSTER ||
        !RacePanel::Get()->m_topSpeed[i].m_first) {
      labels &= ~0x200;
      labels &= ~0x400;
      labels &= ~0x800;
    } else {
      labels |= 0xE00;
    }
    layout->m_shown = labels;
    layout->Draw(0, 16, !m_hudRedraw);
    if ((Font::s_primColour & 0xFFFFFF) != Font::s_colour) {
      Font::s_colour = Font::s_primColour & 0xFFFFFF;
      Font::SetColour();
    }
    ShowDashboard(i, layout);
  }
  if (RaceGap::Get()) {
    RaceGap::Get()->Draw(i);
  }
  if (gGameState.m_mode == GameState::MODE_FREESTYLE &&
      (m_race->m_kind == Race::STATE_RACING ||
       m_race->m_kind == Race::STATE_REPLAYING)) {
    RacePanel::Get()->SetLapTime(m_race);
    DrawPoints(i, entry);
  } else if (gGameState.m_mode == GameState::MODE_TRIAL &&
             m_race->m_kind == Race::STATE_RACING) {
    MarkNextPoint(i);
  }
  if (m_race->m_mode == Race::MODE_TRIAL_2P &&
      (split = gGameState.m_settings.m_splitMode) == 1) {
    HudLabel *label = layout->Get(8, 0);

    if (label) {
      if (i == split) {
        label->m_links.z1 = 0;
        label->m_style.ax = 0;
      } else {
        label->m_links.z1 = 0x20;
        label->m_style.ax = 0x20;
      }
      label->m_place.fl = 1;
    }
  }

  HudContext::Clear();
}

/* The file's .sbss (0x800CB368-0x800CB3A0; docs/data_map.md, ".bss"): the start
 * lights, which raceframe steps too. */
StartLights gStartLights;

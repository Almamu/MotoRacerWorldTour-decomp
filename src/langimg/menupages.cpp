#include "langimg/menupages.h"
#include "common.h"
#include "input.h"
#include "langimg/camera.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frame.h"
#include "langimg/gamestate.h"
#include "langimg/keyseq.h"
#include "langimg/loading.h"
#include "langimg/memcard.h"
#include "langimg/menu.h"
#include "langimg/module.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/picture.h"
#include "langimg/scene.h"
#include "langimg/sfx.h"
#include "langimg/strutil.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include <libgpu.h>
#include <memory.h>
#include <stdio.h>

/* The menus' pages (the old chunk_69;
 * docs/matching/issue-70-langimg-chunk69.md) and their bindings (the old
 * chunk_70's head, below): one file (docs/source_files.md). */

// This file's data (below): the setup banks by track class
extern TrackClassTable gChampSetupBankByClass[];
extern TrackClassTable gSetupBankByClass[];
extern char gMenuTrackItem[];
extern char gMenuRaceCountFormat[], gMenuBdVitesseName[],
    gMenuSpeedRangeFormat[];
extern char gCardTaskName[5];

// Matches with k++ at the body's end rather than in the for, and with k
// stepped after the last section too: that dead set is still there when GCSE
// runs, and without it 11 instructions' registers change.
// The page's name, read twice (here and in StandPage::BdVitesseDraw), stored
// once
char gMenuBdVitesseName[] = "BdVitesse";

void StandPage::UpdateGearing(Scene *o) {
  ScenePage *v = o->m_page;

  if (m_recompute && !stricmp(v->m_name, gMenuBdVitesseName)) {
    int i, k, best, found, row;
    int buf[6];

    k = 0;
    for (i = 0; i < m_motor->m_config.m_gearCount; i++) {
      m_motor->m_config.m_setups[1].m_gearbox[i] = *m_steppers[i]->m_var;
    }
    m_motor->m_config.m_setups[1].m_finalDrive = *m_steppers[6]->m_var;
    m_motor->m_config.m_setups[1].m_wheel = *m_steppers[7]->m_var;
    m_motor->m_config.ApplySetup(m_motor->m_setup, m_motor);
    m_motor->GearTopSpeeds(buf);
    for (i = 0; i < m_motor->m_config.m_gearCount; i++) {
      row = *m_steppers[k]->m_var;
      sprintf(m_ratioNum[k]->m_letters, gMenuIntFormat,
              m_motor->m_config.m_parts->m_gearbox[i][row][0]);
      sprintf(m_ratioDen[k]->m_letters, gMenuIntFormat,
              m_motor->m_config.m_parts->m_gearbox[i][row][1]);
      sprintf(m_topSpeed[k]->m_letters, gMenuIntFormat, SpeedInUnits(buf[k]));
      k++;
    }
    if (m_motor->m_config.m_gearCount == 5) {
      k++;
    }
    row = *m_steppers[k]->m_var;
    sprintf(m_ratioNum[k]->m_letters, gMenuIntFormat,
            m_motor->m_config.m_parts->m_finalDrive[row][0]);
    sprintf(m_ratioDen[k]->m_letters, gMenuIntFormat,
            m_motor->m_config.m_parts->m_finalDrive[row][1]);
    k++;
    row = *m_steppers[k]->m_var;
    sprintf(m_ratioNum[k]->m_letters, gMenuIntFormat,
            m_motor->m_config.m_parts->m_wheel[row][0]);
    sprintf(m_ratioDen[k]->m_letters, gMenuIntFormat,
            m_motor->m_config.m_parts->m_wheel[row][1]);
    k++;
    m_motor->SimAccel(m_speeds, 16, 2000);
    best = 0;
    found = 0;
    m_graphTop = 0;
    m_graphBottom = 0x7FFFFFFF;
    for (k = 1999; k >= 0; k--) {
      int v = m_speeds[k];

      if (best < v) {
        if (!found) {
          best = v;
        }
      } else if (v * 36 / 40960 < best * 36 / 40960) {
        found = 1;
      }
    }
    switch (m_bankWord) {
    case 0:
      m_graphTop = 0x6F1C7;
      break;
    case 1:
      m_graphTop = 0x29AAA;
      break;
    case 2:
      m_graphTop = 0x378E3;
      break;
    }
    m_graphBottom = 0;
    sprintf(m_bestSpeed->m_letters, gMenuIntFormat, SpeedInUnits(best));
    m_recompute = 0;
  }
}

void StandPage::BdVitesseOpen(Scene *o, int) {
  StandPage *s = (StandPage *)o->m_page->m_data;
  Motor *d = s->m_motor;
  int k = 0;
  int i;

  if (d->m_config.m_gearCount == 5) {
    s->m_ratioNum[5]->m_letters[0] = 0;
    s->m_ratioDen[5]->m_letters[0] = 0;
    s->m_topSpeed[5]->m_letters[0] = 0;
    ((WidgetWord *)s->m_gear6Stepper)->m_state = 0;
    s->m_gear6Object->m_flags &= ~Cobjet::FLAG_SHOWN;
  } else {
    ((WidgetWord *)s->m_gear6Stepper)->m_state = Widget::STATE_PRESSABLE;
    s->m_gear6Object->m_flags |= Cobjet::FLAG_SHOWN;
  }
  for (i = 0; i < 6; i++) {
    s->m_steppers[k]->m_max = d->m_config.m_parts->m_choices[i] - 1;
    *s->m_steppers[k]->m_var = (u8)d->m_config.m_setups[1].m_gearbox[i];
    ActionPignon(o, SceneAction::WHY_STEPPED, s->m_steppers[k]);
    k++;
  }
  s->m_steppers[k]->m_max = d->m_config.m_parts->m_choices[6] - 1;
  *s->m_steppers[k]->m_var = (u8)d->m_config.m_setups[1].m_finalDrive;
  ActionPignon(o, SceneAction::WHY_STEPPED, s->m_steppers[k]);
  k++;
  s->m_steppers[k]->m_max = d->m_config.m_parts->m_choices[7] - 1;
  *s->m_steppers[k]->m_var = (u8)d->m_config.m_setups[1].m_wheel;
  ActionPignon(o, SceneAction::WHY_STEPPED, s->m_steppers[k]);
  s->m_setup = d->m_config.m_setups[1];
  s->m_recompute = 1;
}

/* The name copied to the screen's drawing, unless f. */
void StandPage::BdVitesseClose(Scene *o, int f) {
  ScenePage *v;
  StandPage *sc;
  Motor *d;

  v = o->View();
  sc = (StandPage *)v->m_data;
  d = sc->m_motor;
  if (!f) {
    d->m_config.m_setups[1] = sc->m_setup;
  }
}

void StandPage::BdVitesseHandle(Scene *o) {
  if (o->m_page->m_data) {
    ((StandPage *)o->m_page->m_data)->UpdateGearing(o);
  }
}

void StandPage::ActionPignon(Scene *o, int a, Widget *w) {
  WidgetStepper *r = (WidgetStepper *)w;
  int f = (*r->m_var << 12) / (r->m_max - r->m_min);
  Cobjet *t = r->m_object;
  StandPage *sc = (StandPage *)o->m_page->m_data;
  Vector3 v;

  v.Set(*((Vector3 *)t->m_matp->t));
  v.vx = f * 3234 / 4096 - 1617;
  t->m_matp->t[0] = v.vx;
  t->m_matp->t[1] = v.vy;
  t->m_matp->t[2] = v.vz;
  sc->m_recompute = 1;
}

// The speed graph: the frame, both rows of ticks and the curve with its draw
// modes in the original's order. Every packet is a block-local of its own (the
// frame's, the ticks', the curve's line and draw mode, group D73) and the
// switch's 1 a variable set among the frame's stores (group D66).
void StandPage::BdVitesseDraw(Scene *o) {
  ScenePage *v = o->m_page;
  StandPage *g = (StandPage *)v->m_data;
  short c[4]; // the two corners' screen positions
  int x0, y0, x1, y1, lx, ly, w, h, n, x, y, d;
  int one; // the switch's case 1 (below)

  if (stricmp(v->m_name, gMenuBdVitesseName)) {
    return;
  }
  Cobjet::ScreenPosition(&gCamera->m_view, g->m_graphCorner0, (long *)&c[0]);
  Cobjet::ScreenPosition(&gCamera->m_view, g->m_graphCorner1, (long *)&c[2]);
  x0 = c[0];
  y0 = c[1];
  x1 = c[2];
  y1 = c[3];
  w = x1 - x0;
  h = y0 - y1;
  lx = x0;
  ly = y0;
  if (!w) {
    return;
  }
  if (!h) {
    return;
  }
  u32 *pf = (u32 *)gPacketNext; // the frame's packet, a block-local (group D73)
  pf[0] = 0x05000000;
  // The last word stored second: the 0x55555555 is then built first, in $a1,
  // and the packet takes $a2, as the original (group D82)
  pf[5] = GPU_POLYLINE_END;
  pf[1] = (GPU_LINE_F3 << GPU_CODE_SHIFT | 0xFF00);
  pf[2] = XY(x0, y1);
  one = 1;
  pf[3] = XY(x0, y0);
  pf[4] = XY(x1, y0);
  ADD_PRIM(gOt + 1, gPacketNext);
  KEEP_LIVE(one);
  gPacketNext += 0x18;
  switch (g->m_bankWord) {
  case 0:
    n = 4;
    break;
  case 1:
    n = 3;
    break;
  case 2:
    n = 2;
    break;
  }
  for (x = y1; x < y0; x += h / n) {
    u32 *q = (u32 *)
        gPacketNext; // each row's tick in a block-local: the original's $a0

    q[0] = 0x03000000;
    q[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFF00);
    q[2] = XY(x0 - 2, x);
    q[3] = XY(x0 + 2, x);
    // The link as a plain block: the do's NOTE_INSN_LOOP_END made the divide
    // after it a scheduling barrier, so the step's copy went before it (group
    // D82)
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x10;
  }
  for (x = x0; x < x1; x += w / 5) {
    u32 *q = (u32 *)
        gPacketNext; // each row's tick in a block-local: the original's $a0

    q[0] = 0x03000000;
    q[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFF00);
    q[2] = XY(x, y0 - 2);
    q[3] = XY(x, y0 + 2);
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x10;
  }
  {
    int k = 0x7D0000 / w;
    int s = (g->m_graphTop - g->m_graphBottom) / h;

    for (x = x0; x < x1; x += 16) {
      d = (g->m_speeds[(x - x0) * k / 4096] - g->m_graphBottom) / s;
      y = y0 - d;
      u32 *q1 = (u32 *)gPacketNext; // the line's packet: the original's $a1
      q1[0] = 0x03000000;
      q1[1] = ((GPU_LINE_F2 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | 0xFFFF);
      q1[2] = XY(lx, ly);
      q1[3] = XY(x, y);
      ADD_PRIM(gOt + 1, gPacketNext);
      // The draw mode's packet: its first word stored before the step and the
      // second after it, through the stepped pointer (the original's $v1, no
      // copy for the + 4)
      u32 *q2 = (u32 *)gPacketNext;
      q2[4] = 0x01000000;
      q2 += 4;
      q2[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
               1 << GPU_DRAW_RATE_SHIFT);
      {
        unsigned long *ot = gOt + 1;

        gPacketNext = (u8 *)q2;
        ADD_PRIM(ot, gPacketNext);
      }
      // A workaround: the last step is a load of gPacketNext that reload_cse
      // makes a copy of $v1 (addu $v0, $v1, $zero). OPAQUE(q2) makes cse2
      // forget that gPacketNext holds q2, so the load survives it; the asm is
      // then dead and flow deletes it before reload. lx = x first: sched1 then
      // puts the load after it and the load's pseudo takes $v0 (group D82).
      OPAQUE(q2);
      lx = x;
      gPacketNext += 8;
      ly = y;
    }
  }
}

// A speed's line in StandPage::ShowStats, written twice and stored once
char gMenuSpeedRangeFormat[] = "0 - %d %s";

// A time in hundredths as seconds and hundredths, or none (its two formats
// stored once, though it's inlined four times)
inline void StandPage::ShowTime(int k, int v) {
  if (v) {
    sprintf(m_measureTexts[k]->m_letters, "%d.%02ds", v / 100, v % 100);
  } else {
    sprintf(m_measureTexts[k]->m_letters, "-.-");
  }
}

/* The run's measures, sampled from its speeds, in tenths, then shown. */
void StandPage::ShowStats(Scene *o) {
  StandPage *s = (StandPage *)o->m_page->m_data;
  Motor *d = s->m_motor;
  MotorStats *r;
  int n;
  char *a;

  d->m_config.ApplySetup(d->m_setup, d);
  d->SimAccel(s->m_speeds, 16, 2000);
  r = &s->m_stats[s->m_bankWord + gGameState.m_settings.m_speedUnits * 3];
  r->m_speed1Time = 0;
  r->m_speed2Time = 0;
  r->m_dist1Time = 0;
  r->m_dist2Time = 0;
  r->m_topSpeedTime = 0;
  r->m_rangeTime = 0;
  d->RunStats(s->m_speeds, 16, 2000, r);
  r->m_speed1Time /= 10;
  r->m_speed2Time /= 10;
  r->m_dist1Time /= 10;
  r->m_dist2Time /= 10;
  r->m_topSpeedTime /= 10;
  r->m_rangeTime /= 10;
  sprintf(s->m_measureTexts[8]->m_letters, gMenuSpeedRangeFormat, r->m_speed1,
          gTexts->Get(s->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
  s->ShowTime(0, r->m_speed1Time);
  sprintf(s->m_measureTexts[9]->m_letters, gMenuSpeedRangeFormat, r->m_speed2,
          gTexts->Get(s->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
  s->ShowTime(1, r->m_speed2Time);
  s->ShowTime(2, r->m_dist1Time);
  s->ShowTime(3, r->m_dist2Time);
  sprintf(s->m_measureTexts[10]->m_letters, "%d - %d %s", r->m_rangeLo,
          r->m_rangeHi,
          gTexts->Get(s->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
  s->ShowTime(4, r->m_rangeTime);
  // The original's format has a 0 flag a string doesn't take: called through
  // its address, which -Wall's format check doesn't follow (the same call)
  (&sprintf)(s->m_measureTexts[5]->m_letters, "%d %02s",
             SpeedInUnits(r->m_topSpeed),
             gTexts->Get(s->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
  if (r->m_topSpeedTime) {
    a = gTexts->Get(s->m_topSpeedLabel);
    sprintf(s->m_measureTexts[6]->m_letters, "%s %d.%02ds", a,
            r->m_topSpeedTime / 100, r->m_topSpeedTime % 100);
  } else {
    sprintf(s->m_measureTexts[6]->m_letters, "%s -.-",
            gTexts->Get(s->m_topSpeedLabel));
  }
  n = SpeedInUnits(r->m_dist1Speed);
  sprintf(s->m_measureTexts[7]->m_letters, "%s %d %s",
          gTexts->Get(s->m_dist1Label), n,
          gTexts->Get(s->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
}

/* The view's four items shown (flag 2) or hidden, and its layout's two
 * values set to match. */
void StandPage::ShowPits(ScenePage *v, int on) {
  StandPage *s = (StandPage *)v->m_data;

  if (on) {
    s->m_pitsWidgets[0]->m_object->m_flags |= Cobjet::FLAG_SHOWN;
    s->m_pitsWidgets[1]->m_object->m_flags |= Cobjet::FLAG_SHOWN;
    s->m_pitsObjects[0]->m_flags |= Cobjet::FLAG_SHOWN;
    s->m_pitsObjects[1]->m_flags |= Cobjet::FLAG_SHOWN;
    v->m_groups[1].m_lists->m_count = 0;
    v->m_groups[0].m_lists->m_count = 2;
    v->GroupShow(0, 3, 0, 1, -1, 0);
  } else {
    s->m_pitsWidgets[0]->m_object->m_flags &= ~Cobjet::FLAG_SHOWN;
    s->m_pitsWidgets[1]->m_object->m_flags &= ~Cobjet::FLAG_SHOWN;
    s->m_pitsObjects[0]->m_flags &= ~Cobjet::FLAG_SHOWN;
    s->m_pitsObjects[1]->m_flags &= ~Cobjet::FLAG_SHOWN;
    v->m_groups[1].m_lists->m_count = s->m_listCount;
    v->m_groups[0].m_lists->m_count = 0;
  }
}

void StandPage::Handle(Scene *o) {
  ScenePage *v = o->m_page;
  StandPage *sc = (StandPage *)v->m_data;

  if (stricmp(v->m_name, "Stand")) {
    return;
  }
  if (sc->m_pitsShown) {
    if (sc->m_pitsYes) {
      StandPage *s2 = (StandPage *)v->m_data;
      MenuVars *q = &((MenuVarBuf *)o->m_varBuf)->m_menu;

      s2->m_motor->m_config.m_setups[1] = s2->m_motor->m_config.m_setups[0];
      q->m_tiresType = (u8)s2->m_motor->m_config.m_setups[1].m_tyres;
      q->m_suspensionType = (u8)s2->m_motor->m_config.m_setups[1].m_suspension;
      ShowStats(o);
      ShowPits(v, 0);
      s2->m_pitsShown = 0;
    } else if (sc->m_pitsNo) {
      ShowPits(v, 0);
      sc->m_pitsShown = 0;
    }
    o->SetButtonImage();
  } else if (sc->m_clearAsked) {
    ShowPits(v, 1);
    sc->m_pitsShown = 1;
    o->SetButtonImage();
  }
  sc->m_clearAsked = 0;
  sc->m_pitsYes = 0;
  sc->m_pitsNo = 0;
}

/* The view's record picked by the mode, the track's laps and the
 * player, its name the saved one; then the view's items hidden. */
void StandPage::Open(Scene *o, int) {
  ScenePage *v = o->m_page;
  MenuVars *q = &((MenuVarBuf *)o->m_varBuf)->m_menu;
  StandPage *s = (StandPage *)v->m_data;
  TrackClassTable t = gSetupBankByClass[0];

  if (!s->m_motor) {
    Motor *d = s->m_motors;
    int k =
        t.m_byClass[TrackList::Get()->m_tracks[gGameState.m_track].m_class - 1];

    s->m_bankWord = k;
    d += gGameState.m_p1Bike + gGameState.m_bike * 8 + k * 16;
    s->m_motor = d;
    d->m_config.m_setups[1] = *gGameState.CurrentSetup();
    q->m_tiresType = (u8)s->m_motor->m_config.m_setups[1].m_tyres;
    q->m_suspensionType = (u8)s->m_motor->m_config.m_setups[1].m_suspension;
    Music::Play(3, 1);
    d->m_setup = 1;
    s->m_listCount = v->m_groups[1].m_lists->m_count;
  }
  s->m_clearAsked = 0;
  s->m_pitsYes = 0;
  s->m_pitsNo = 0;
  s->m_pitsShown = 0;
  ShowPits(v, 0);
  ShowStats(o);
}

void StandPage::Close(Scene *o, int f) {
  ScenePage *v;
  StandPage *sc;
  MenuVars *q;

  v = o->View();
  q = &((MenuVarBuf *)o->m_varBuf)->m_menu;
  sc = (StandPage *)v->m_data;
  ShowPits(v, 0);
  if (!f) {
    MotorSetup *d;

    sc->m_motor->m_config.m_setups[1].m_tyres = q->m_tiresType;
    sc->m_motor->m_config.m_setups[1].m_suspension = q->m_suspensionType;
    d = gGameState.CurrentSetup();
    *d = sc->m_motor->m_config.m_setups[1];
    sc->m_motor = 0;
    Music::Play(11, 1);
  }
}

void StandPage::ActionPitsYes(Scene *o, int s, Widget *) {
  StandPage *sc = (StandPage *)o->m_page->m_data;

  if (s == SceneAction::WHY_PRESSED) {
    sc->m_pitsYes = 1;
  }
}

void StandPage::ActionPitsNo(Scene *o, int s, Widget *) {
  StandPage *sc = (StandPage *)o->m_page->m_data;

  if (s == SceneAction::WHY_PRESSED) {
    sc->m_pitsNo = 1;
  }
}

void StandPage::ActionClear(Scene *o, int s, Widget *) {
  StandPage *sc = (StandPage *)o->m_page->m_data;

  if (s == SceneAction::WHY_PRESSED) {
    sc->m_clearAsked = 1;
  }
}

/* The record set up for the current track (gGameState.m_track): its number in
 * the screen and the record, its value from the table by the track's laps, an
 * entry's line printed into the screen's text. */
// The record's address is kept in one saved register, as the original's: h
// is cleared after the first call (a dead store, deleted later), so CSE
// forgets that q is h + 8. Otherwise it rewrites q->m_00's address as
// h->m_08, and h is kept in a saved register of its own.
void WorldPage::SrChampPreOpen(Scene *o, int) {
  u8 *h = o->m_varBuf;
  MenuVars *q = (MenuVars *)(h + 8);
  ScenePage *v = o->m_page;
  WorldPage *sc = (WorldPage *)v->m_data;
  GameSettings *p = (GameSettings *)o->m_shared;

  o->SaveState();
  h = 0;
  if (p->m_restartMenu != 5) {
    Race::SettingsFromMenu();
  }
  Race::ChooseTrack();
  if (sc) {
    TrackClassTable t = gChampSetupBankByClass[0];
    Championship *l;
    ChampProgress *ps;
    ChampStage *e;

    q->m_curSelectTrack = sc->m_next = gGameState.m_track;
    sc->m_shown = -1;
    q->m_nMotos =
        t.m_byClass[TrackList::Get()->m_tracks[gGameState.m_track].m_class - 1];
    l = Championship::Current();
    ps = ChampProgress::Current();
    e = l->m_stages + ps->m_stage;
    sprintf(v->ObjectText(gMenuTrackItem)->m_letters, gMenuRaceCountFormat,
            ps->m_race + 1, e->m_races);
    q->m_nMotosType = gGameState.m_bike + q->m_nMotos * 2;
  }
}

// The record's address in one saved register through h cleared after the
// first call, as WorldPage::SrChampPreOpen; the pad read before the screen.
void WorldPage::SrSinglePreOpen(Scene *o, int) {
  u8 *h = o->m_varBuf;
  MenuVars *q = (MenuVars *)(h + 8);
  GameSettings *p = (GameSettings *)o->m_shared;
  WorldPage *sc = (WorldPage *)o->m_page->m_data;

  o->SaveState();
  h = 0;
  if (p->m_restartMenu != 5) {
    Race::SettingsFromMenu();
  }
  Race::ChooseTrack();
  if (sc) {
    TrackClassTable t = gChampSetupBankByClass[0];

    q->m_curSelectTrack = sc->m_next = gGameState.m_track;
    sc->m_shown = -1;
    q->m_nMotos =
        t.m_byClass[TrackList::Get()->m_tracks[gGameState.m_track].m_class - 1];
    q->m_curSelectTrack = sc->m_next = gGameState.m_track;
    q->m_nMotosType = gGameState.m_bike + q->m_nMotos * 2;
  }
}

void FirstPage::Open(Scene *o, int) {
  o->m_timeLimit = 20000;
  o->m_time = 0;
  o->m_flags &= ~Scene::FLAG_BUTTONS;
}

void FirstPage::Disp(Scene *o) {
  if (!o->m_state) {
    BsPicture *a = (BsPicture *)Vrm::s_table[112];
    char *p = new char[0x7000];
    WorkBuf b;

    b.Set(p, 0x7000);
    b.DecodePicture(a, 1, 0, gDrawBuffer << 8, 0);
    if (p) {
      delete[] p;
    }
  }
  o->ClearHistory();
}

void FirstPage::Close(Scene *o, int) {
  o->SaveState();
  o->m_timeLimit = -1;
  o->m_time = 0;
  Music::Stop(1);
}

void CardTask::LectureOpen(Scene *o, int) {
  CardTask *sc = (CardTask *)o->m_page->m_data;

  sc->StartupBegin();
  sc->Init(gCardTaskName, 0, gGameStatePtr, 0x15AC);
}

void CardTask::LectureClose(Scene *o, int) {
  ScenePage *v;
  CardTask *sc;
  GameSettings *p;

  v = o->View();
  sc = (CardTask *)v->m_data;
  p = (GameSettings *)o->m_shared;
  if (sc->m_done) {
    Display *g;

    memcpy(gGameStatePtr, sc->Data(), 0x15AC);
    o->SetState((int *)&sc->Data()->m_settings, 0x154, (u32)-1, 1, 1);
    g = gDisplay;
    g->m_x = sc->Data()->m_settings.m_screenX;
    g->m_y = sc->Data()->m_settings.m_screenY;
    g->ApplySettings();
    p->m_sound.Apply();
  }
  sc->StartupEnd();
  p->m_pageButton[2] = 0;
  p->m_pageButton[0] = 0;
  Music::Play(11, 1);
  o->ClearHistory();
  o->m_flags |= Scene::FLAG_BUTTONS;
  Sfx::Play(12, 0x7F);
}

void NewChampPage::ActionClear(Scene *o, int s, Widget *) {
  GameSettings *p = (GameSettings *)o->m_shared;
  u32 i;

  if (s == SceneAction::WHY_PRESSED) {
    p->m_thirdChamp = 0;
    for (i = 0; i < 3; i++) {
      p->m_champ[i].m_stage = 0;
      p->m_champ[i].m_race = 0;
      p->m_champ[i].m_place[0] = 0;
      p->m_champ[i].m_place[1] = -1;
      p->m_champ[i].m_place[2] = -1;
    }
  }
}

/* A script's cheat: its code looked up in gCheatSeqs's list, then the
 * matching effect (or a debug flag toggled), and a flash. */
void StartPage::CheatKey(Ev *it, CModule *module, ScenePlayer *c) {
  Scene *o = c->m_scene;
  ScenePage *v;
  GameSettings *p;
  int k;

  v = o->View();
  p = (GameSettings *)o->m_shared;
  k = KeySeq::Feed(it->cur, gCheatSeqs, gCheatSeqCount, -1);
  if (k != -1) {
    switch (k) {
    case GameState::CHEAT_ALL_TRACKS: {
      int i;

      for (i = 0; i < 18; i++) {
        p->m_tracks[i] = 1; // the tracks, then the first 7 flags
      }
      break;
    }
    case GameState::CHEAT_BONUS_BIKES:
      p->m_flags[7] = 1;
      p->m_flags[8] = 1;
      break;
    case GameState::CHEAT_ALL_STAGES: {
      u32 i;

      for (i = 0; i < 3; i++) {
        p->m_champ[i].m_stage = 0;
        p->m_champ[i].m_race = 0;
        p->m_champ[i].m_place[0] = 0;
        p->m_champ[i].m_place[1] = 0;
        p->m_champ[i].m_place[2] = 0;
      }
    }
    case GameState::CHEAT_WORLD_TOUR:
      p->m_thirdChamp = 1;
      break;
    case GameState::CHEAT_END_CINE:
      o->m_flags |= Scene::FLAG_LEAVE;
      ((CModuleMenu *)module)->m_endCineCheat = 1;
      break;
    default:
      gGameState.m_cheats ^= 1 << k;
      break;
    }
  }
  if (v->m_layerSet && k != -1) {
    int lo = 0xDFDFDF;
    int hi = 0xFFFFFF;
    SceneLayer *f = &o->m_layer;

    o->m_layer.m_from[1].w = hi;
    o->m_layer.m_from[2].w = hi;
    o->m_layer.m_from[0].w = lo;
    o->m_layer.m_from[3].w = lo;
    f->m_fadeTime = 500;
    f->m_fade = 0;
    Sfx::Play(6, 127);
  }
}

/* The rest of the file's .data (0x800C9330): its tables and strings, chunk_70's
 * two bindings' pointers (read with $gp there), the cheats' sequences and the
 * card file's name. chunk_70's words among this file's: 69/70 interleave, one
 * file? */
TrackClassTable gSetupBankByClass[1] = {{{2, 1, 0}}};
TrackClassTable gChampSetupBankByClass[1] = {{{1, 1, 0}}};
char gMenuTrackItem[] = "f_track (1)";
char gMenuRaceCountFormat[] = "%d/%d";
SceneBindings *gMenuBindings = 0;
SceneBindings *gOptionBindings = 0;
// The cheats' sequences (keyseq.h): each a value and its keys
KeySeq gCheatSeqs[11] = {
    {0, 0, 0, 0, {0x40, 0x10, 0x10, 0x20, 0x1000, 0x8000, 0x200, 0}},
    {0, 0, 0, 1, {0x80, 0x20, 0x80, 0x20, 0x8000, 0x2000, 0, 0}},
    {0, 0, 0, 2, {0x20, 0x80, 0x40, 0x10, 0x2000, 0x10, 0x40, 0}},
    {0, 0, 0, 3, {0x80, 0x10, 0x20, 0x40, 0x1000, 0x20, 0x20, 0}},
    {0, 0, 0, 4, {0x2000, 0x8000, 0x2000, 0x10, 0x10, 0x10, 0, 0}},
    {0, 0, 0, 5, {0x8000, 0x1000, 0x2000, 0x2000, 0x10, 0x10, 0x80, 0}},
    {0, 0, 0, 6, {0x8000, 0x1000, 0x8000, 0x2000, 0x20, 0x10, 0x20, 0}},
    {0, 0, 0, 7, {0x8000, 0x1000, 0x2000, 0x1000, 0x80, 0x400, 0x200, 0}},
    {0, 0, 0, 8, {0x8000, 0x8000, 0x1000, 0x1000, 0x2000, 0x40, 0x40, 0}},
    {0, 0, 0, 9, {0x8000, 0x8000, 0x8000, 0x2000, 0x2000, 0x2000, 0x10, 0}},
    {0, 0, 0, 10, {0x10, 0x10, 0x80, 0x40, 0x40, 0x20, 0x2000, 0}},
};
int gCheatSeqCount = 11;
char gCardTaskName[5] = "MRWT";

/* The old chunk_70's head: the start page, the menus' bindings and the
 * settings' table, built by the static initializer that ends the file
 * (docs/matching/issue-71-langimg-chunk70.md) */

// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss";
// gMenuData aligned to 8)

void StartPage::Handle(Scene *m) {
  ScenePage *h = m->m_page;
  Widget *b;
  WidgetList *x;
  int r;

  if (stricmp(h->m_name, "Start")) {
    return;
  }
  b = h->FindWidget("B2");
  x = h->GroupList(1, 0);
  r = InputCountPads();
  if (r != 2) {
    ((WidgetWord *)b)->m_state = 0;
    ((WidgetWord *)b)->m_greyed = 1;
    if (x->m_focus == 2) {
      x->FocusPrev(m);
    }
    ((CobjetVFonts *)b->m_object)->m_colour = b->m_grey;
  } else {
    ((WidgetWord *)b)->m_state = Widget::STATE_PRESSABLE;
    ((WidgetWord *)b)->m_greyed = 0;
    if (x->m_focus != 2) {
      ((CobjetVFonts *)b->m_object)->m_colour = 0x7F7F7F;
    }
  }
}

void StartPage::Draw(Scene *) {
  if (gGameState.m_cheats & (1 << GameState::CHEAT_BUILD_TEXT)) {
    char *s = "Beta V 0.50e \nAug 25 2000-17:01:47.";
    Font *h = gFontTable->Key(1);

    Font::s_flags = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_BOTTOM;
    h->DrawText(s, 0x100, 0x100);
  }
}

void StartPage::Start(Scene *m, int) { m->SetKey(0x15, 0, CheatKey); }

void BonusPage::Open(Scene *, int) {
  int k;

  if (gGameState.m_raceVarBonus == 1 || gGameState.m_raceVarBonus == 4) {
    k = 0x13;
  } else {
    k = 0x12;
  }
  Music::Play(k, 0);
}

void TimeAttackPage::Open(Scene *m, int) { m->m_light = 0x85; }

void TimeAttackPage::Close(Scene *m, int) { m->m_light = 0x84; }

/* The menus' bindings: each page's hooks, actions and callbacks by name
   (the handlers declared in menupages.h). */

// clang-format off

// The hooks' and actions' names are named strings, each defined before its
// table: some are in two entries ("STANDOPEN", "STANDCLOSE") or in two tables
// (gOptionActions has gMenuActions' last two), and the file's literals aren't
// merged (-fwritable-strings). The callbacks' are literals, written out just
// before their table.

char gMenuDragsterOpenName[] = "DRAGSTEROPEN";
char gMenuTrialOpenName[] = "TRIALOPEN";
char gMenuTrafficOpenName[] = "TRAFFICOPEN";
char gMenuSrChampPreOpenName[] = "SRCHAMPPREOPEN";
char gMenuSrSinglePreOpenName[] = "SRSINGLEPREOPEN";
char gMenuLectureOpenName[] = "LECTUREOPEN";
char gMenuLectureCloseName[] = "LECTURECLOSE";
char gMenuStandOpenName[] = "STANDOPEN";
char gMenuStandCloseName[] = "STANDCLOSE";
char gMenuCurveOpenName[] = "CURVEOPEN";
char gMenuCurveCloseName[] = "CURVECLOSE";
char gMenuBdVitesseOpenName[] = "BDVITESSEOPEN";
char gMenuBdVitesseCloseName[] = "BDVITESSECLOSE";
char gMenuConfigurationStartName[] = "CONFIGURATIONSTART";
char gMenuConfigurationCloseName[] = "CONFIGURATIONCLOSE";
char gMenu1erPageOpenName[] = "1ERPAGEOPEN";
char gMenu1erPageCloseName[] = "1ERPAGECLOSE";
char gMenuStartStartName[] = "STARTSTART";
char gMenuMotosOpenName[] = "MOTOSOPEN";
char gMenuMotosCloseName[] = "MOTOSCLOSE";
char gMenuMotos2OpenName[] = "MOTOS2OPEN";
char gMenuMotos2CloseName[] = "MOTOS2CLOSE";
char gMenuWorldOpenName[] = "WORLDOPEN";
char gMenuWorld2OpenName[] = "WORLD2OPEN";
char gMenuSaveOpenName[] = "SAVEOPEN";
char gMenuSaveCloseName[] = "SAVECLOSE";
char gMenuLoadOpenName[] = "LOADOPEN";
char gMenuLoadCloseName[] = "LOADCLOSE";
char gMenuScreenPosStartName[] = "SCREENPOSSTART";
char gMenuScreenPosCloseName[] = "SCREENPOSCLOSE";
char gMenuSoundCloseName[] = "SOUNDCLOSE";
char gMenuTimeAttackOpenName[] = "TIMEATTACKOPEN";
char gMenuTimeAttackCloseName[] = "TIMEATTACKCLOSE";
char gMenuSc500OpenName[] = "SC.500OPEN";
char gMenuScDragOpenName[] = "SC.DRAGOPEN";
char gMenuSc250OpenName[] = "SC.250OPEN";
char gMenuScFreestyleOpenName[] = "SC.FREESTYLEOPEN";
char gMenuScTrafficOpenName[] = "SC.TRAFFICOPEN";
char gMenuScTrialOpenName[] = "SC.TRIALOPEN";
char gMenuScDrag2OpenName[] = "SC.DRAG2OPEN";
char gMenuScTraffic2OpenName[] = "SC.TRAFFIC2OPEN";
char gMenuScTrial2OpenName[] = "SC.TRIAL2OPEN";
SceneHook gMenuHooks[] = {
    {gMenuDragsterOpenName, WorldPage::DragsterOpen},
    {gMenuTrialOpenName, WorldPage::TrialOpen},
    {gMenuTrafficOpenName, WorldPage::TrafficOpen},
    {gMenuSrChampPreOpenName, WorldPage::SrChampPreOpen},
    {gMenuSrSinglePreOpenName, WorldPage::SrSinglePreOpen},
    {gMenuLectureOpenName, CardTask::LectureOpen},
    {gMenuLectureCloseName, CardTask::LectureClose},
    {gMenuStandOpenName, StandPage::Open},
    {gMenuStandCloseName, StandPage::Close},
    {gMenuStandOpenName, StandPage::Open},
    {gMenuStandCloseName, StandPage::Close},
    {gMenuCurveOpenName, StandPage::CurveOpen},
    {gMenuCurveCloseName, StandPage::CurveClose},
    {gMenuBdVitesseOpenName, StandPage::BdVitesseOpen},
    {gMenuBdVitesseCloseName, StandPage::BdVitesseClose},
    {gMenuConfigurationStartName, ConfigPage::Start},
    {gMenuConfigurationCloseName, ConfigPage::Close},
    {gMenu1erPageOpenName, FirstPage::Open},
    {gMenu1erPageCloseName, FirstPage::Close},
    {gMenuStartStartName, StartPage::Start},
    {gMenuMotosOpenName, MotosPage::Open},
    {gMenuMotosCloseName, MotosPage::Close},
    {gMenuMotos2OpenName, MotosPage::Open},
    {gMenuMotos2CloseName, MotosPage::Close},
    {gMenuWorldOpenName, WorldPage::Open},
    {gMenuWorld2OpenName, WorldPage::Open},
    {gMenuSaveOpenName, CardTask::SaveOpen},
    {gMenuSaveCloseName, CardTask::SaveClose},
    {gMenuLoadOpenName, CardTask::LoadOpen},
    {gMenuLoadCloseName, CardTask::LoadClose},
    {gMenuScreenPosStartName, ScreenPosPage::Start},
    {gMenuScreenPosCloseName, ScreenPosPage::Close},
    {gMenuSoundCloseName, SoundPage::Close},
    {gMenuTimeAttackOpenName, TimeAttackPage::Open},
    {gMenuTimeAttackCloseName, TimeAttackPage::Close},
    {gMenuSc500OpenName, BonusPage::Open},
    {gMenuScDragOpenName, BonusPage::Open},
    {gMenuSc250OpenName, BonusPage::Open},
    {gMenuScFreestyleOpenName, BonusPage::Open},
    {gMenuScTrafficOpenName, BonusPage::Open},
    {gMenuScTrialOpenName, BonusPage::Open},
    {gMenuScDrag2OpenName, BonusPage::Open},
    {gMenuScTraffic2OpenName, BonusPage::Open},
    {gMenuScTrial2OpenName, BonusPage::Open},
};

char gMenuActionPignonName[] = "PIGNON";
char gMenuActionClearName[] = "CLEAR";
char gMenuActionPitsYesName[] = "PitsYes";
char gMenuActionPitsNoName[] = "PitsNo";
char gMenuActionVibName[] = "VIB";
char gMenuActionClearChampName[] = "CLEARCHAMP";
char gMenuActionSndCbName[] = "SNDCB";
char gMenuActionSndMasterCbName[] = "SNDMASTERCB";
SceneAction gMenuActions[] = {
    {gMenuActionPignonName, StandPage::ActionPignon},
    {gMenuActionClearName, StandPage::ActionClear},
    {gMenuActionPitsYesName, StandPage::ActionPitsYes},
    {gMenuActionPitsNoName, StandPage::ActionPitsNo},
    {gMenuActionVibName, ConfigPage::ActionVib},
    {gMenuActionClearChampName, NewChampPage::ActionClear},
    {gMenuActionSndCbName, SoundPage::ActionVolume},
    {gMenuActionSndMasterCbName, SoundPage::ActionMasterVolume},
};

SceneCallback gMenuCallbacks[] = {
    {"SRCHAMPDISP", WorldPage::SrDisp},
    {"SRSINGLEDISP", WorldPage::SrDisp},
    {"LECTUREHANDLE", CardTask::LectureHandle},
    {"STANDHANDLE", StandPage::Handle},
    {"CURVEDRAW", StandPage::CurveDraw},
    {"BDVITESSEDRAW", StandPage::BdVitesseDraw},
    {"BDVITESSEHANDLE", StandPage::BdVitesseHandle},
    {"CONFIGURATIONHANDLE", ConfigPage::Handle},
    {"1ERPAGEDISP", FirstPage::Disp},
    {"WORLDENDDRAW", WorldPage::EndDraw},
    {"WORLD2ENDDRAW", WorldPage::EndDraw},
    {"WORLDDISP", WorldPage::Disp},
    {"MOTOSHANDLE", MotosPage::Handle},
    {"MOTOSDRAW", MotosPage::Draw},
    {"MOTOS2HANDLE", MotosPage::Handle},
    {"MOTOS2DRAW", MotosPage::Draw},
    {"SAVEDRAW", CardTask::SaveDraw},
    {"SAVEHANDLE", CardTask::SaveHandle},
    {"LOADDRAW", CardTask::LoadDraw},
    {"LOADHANDLE", CardTask::LoadHandle},
    {"SOUNDHANDLE", SoundPage::Handle},
    {"STARTDRAW", StartPage::Draw},
    {"STARTHANDLE", StartPage::Handle},
};

// The option page's one-entry tables are 8 bytes, small data to GCC once
// defined, which moves CModuleGameMenu::BindingsInit's address loads: it reads them
// through these unsized declarations, the tables defined after it.
extern SceneHook gOptionHooks[];
extern SceneCallback gOptionCallbacks[];
extern SceneNamed gOptionData[];
extern SceneAction gOptionActions[];

// clang-format on

void CModuleMenu::BindingsInit(void) {
  SceneBindings *t = new SceneBindings;

  t->m_hooks = gMenuHooks;
  t->m_hookCount = 0x2C;
  t->m_actions = gMenuActions;
  t->m_actionCount = 8;
  t->m_callbacks = gMenuCallbacks;
  t->m_callbackCount = 0x17;
  t->m_data = gMenuData;
  t->m_dataCount = 0xF;
  gMenuBindings = t;
}

void CModuleGameMenu::BindingsInit(void) {
  SceneBindings *t = new SceneBindings;

  t->m_hooks = gOptionHooks;
  t->m_hookCount = 1;
  t->m_actions = gOptionActions;
  t->m_actionCount = 2;
  t->m_callbacks = gOptionCallbacks;
  t->m_callbackCount = 1;
  t->m_data = gOptionData;
  t->m_dataCount = 1;
  gOptionBindings = t;
}

// The option page's tables, defined after their user (above)
// clang-format off
SceneHook gOptionHooks[] = {
    {"OPTIONCLOSE", OptionPage::Close},
};

SceneAction gOptionActions[] = {
    {gMenuActionSndCbName, SoundPage::ActionVolume},
    {gMenuActionSndMasterCbName, SoundPage::ActionMasterVolume},
};

SceneCallback gOptionCallbacks[] = {
    {"OPTIONHANDLE", OptionPage::Handle},
};

SceneNamed gOptionData[] = {
    {"", 0},
};
// clang-format on

void CModuleMenu::BindingsFree(void) {
  if (gMenuBindings) {
    delete gMenuBindings;
    gMenuBindings = 0;
  }
}

void CModuleGameMenu::BindingsFree(void) {
  if (gOptionBindings) {
    delete gOptionBindings;
    gOptionBindings = 0;
  }
}

/* The settings' names and values (this file's .sbss): the pages are
 * variables, so GCC's static initializer builds the table, each entry cleared,
 * set and copied in, under its sentry (__sngMenuData, -fconserve-space). */
SceneNamed gMenuData[15] = {
    {"MOTOS", gMotosPage},
    {"MOTOS2", gMotos2Page},
    {"WORLD", WorldPage::Get()},
    {"LOAD", gLoadPage},
    {"SAVE", gSavePage},
    {"CONFIGURATION", ConfigPage::Get()},
    {"BDVITESSE", StandPage::Get()},
    {"CURVE", StandPage::Get()},
    {"STAND", StandPage::Get()},
    {"LECTURE", gLoadPage},
    {"SRCHAMP", WorldPage::Get()},
    {"SRSINGLE", WorldPage::Get()},
    {"DRAGSTER", WorldPage::Get()},
    {"TRIAL", WorldPage::Get()},
    {"TRAFFIC", WorldPage::Get()},
};

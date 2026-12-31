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
#include "langimg/units.h"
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

void StandPage::UpdateGearing(Scene *scene) {
  ScenePage *page = scene->m_page;

  if (m_recompute && !stricmp(page->m_name, gMenuBdVitesseName)) {
    int i, k, bestSpeed, peakPassed, choice;
    int topSpeeds[MOTOR_PARTS_MAX_GEARS];

    k = 0;
    for (i = 0; i < m_motor->m_config.m_gearCount; i++) {
      m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER].m_gearbox[i] =
          *m_steppers[i]->m_var;
    }
    m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER].m_finalDrive =
        *m_steppers[MotorParts::PART_FINAL_DRIVE]->m_var;
    m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER].m_wheel =
        *m_steppers[MotorParts::PART_WHEEL]->m_var;
    m_motor->m_config.ApplySetup(m_motor->m_setup, m_motor);
    m_motor->GearTopSpeeds(topSpeeds);
    for (i = 0; i < m_motor->m_config.m_gearCount; i++) {
      choice = *m_steppers[k]->m_var;
      sprintf(m_ratioNum[k]->m_letters, gMenuIntFormat,
              m_motor->m_config.m_parts->m_gearbox[i][choice][0]);
      sprintf(m_ratioDen[k]->m_letters, gMenuIntFormat,
              m_motor->m_config.m_parts->m_gearbox[i][choice][1]);
      sprintf(m_topSpeed[k]->m_letters, gMenuIntFormat,
              SpeedInUnits(topSpeeds[k]));
      k++;
    }
    if (m_motor->m_config.m_gearCount == 5) {
      k++;
    }
    choice = *m_steppers[k]->m_var;
    sprintf(m_ratioNum[k]->m_letters, gMenuIntFormat,
            m_motor->m_config.m_parts->m_finalDrive[choice][0]);
    sprintf(m_ratioDen[k]->m_letters, gMenuIntFormat,
            m_motor->m_config.m_parts->m_finalDrive[choice][1]);
    k++;
    choice = *m_steppers[k]->m_var;
    sprintf(m_ratioNum[k]->m_letters, gMenuIntFormat,
            m_motor->m_config.m_parts->m_wheel[choice][0]);
    sprintf(m_ratioDen[k]->m_letters, gMenuIntFormat,
            m_motor->m_config.m_parts->m_wheel[choice][1]);
    k++;
    m_motor->SimAccel(m_speeds, STAND_PAGE_SPEED_STEP,
                      STAND_PAGE_SPEED_SAMPLES);
    bestSpeed = 0;
    peakPassed = 0;
    m_graphTop = 0;
    m_graphBottom = 0x7FFFFFFF; // INT_MAX
    // the best speed before the run's speeds (in whole km/h, SpeedInUnits'
    // scale) start falling, read from the end
    for (k = STAND_PAGE_SPEED_SAMPLES - 1; k >= 0; k--) {
      int speed = m_speeds[k];

      if (bestSpeed < speed) {
        if (!peakPassed) {
          bestSpeed = speed;
        }
      } else if (speed * 36 / 40960 < bestSpeed * 36 / 40960) {
        peakPassed = 1;
      }
    }
    switch (m_bankWord) {
    case 0:
      m_graphTop = KMH(400);
      break;
    case 1:
      m_graphTop = KMH(150);
      break;
    case 2:
      m_graphTop = KMH(200);
      break;
    }
    m_graphBottom = 0;
    sprintf(m_bestSpeed->m_letters, gMenuIntFormat, SpeedInUnits(bestSpeed));
    m_recompute = 0;
  }
}

void StandPage::BdVitesseOpen(Scene *scene, int) {
  StandPage *stand = (StandPage *)scene->m_page->m_data;
  Motor *motor = stand->m_motor;
  int k = 0;
  int i;

  if (motor->m_config.m_gearCount == 5) {
    stand->m_ratioNum[5]->m_letters[0] = 0;
    stand->m_ratioDen[5]->m_letters[0] = 0;
    stand->m_topSpeed[5]->m_letters[0] = 0;
    ((WidgetWord *)stand->m_gear6Stepper)->m_state = 0;
    stand->m_gear6Object->m_flags &= ~Cobjet::FLAG_SHOWN;
  } else {
    ((WidgetWord *)stand->m_gear6Stepper)->m_state = WIDGET_STATE_PRESSABLE;
    stand->m_gear6Object->m_flags |= Cobjet::FLAG_SHOWN;
  }
  for (i = 0; i < MOTOR_PARTS_MAX_GEARS; i++) {
    stand->m_steppers[k]->m_max = motor->m_config.m_parts->m_choices[i] - 1;
    *stand->m_steppers[k]->m_var =
        (u8)motor->m_config.m_setups[MotorConfig::SETUP_PLAYER].m_gearbox[i];
    ActionPignon(scene, SceneAction::WHY_STEPPED, stand->m_steppers[k]);
    k++;
  }
  stand->m_steppers[k]->m_max =
      motor->m_config.m_parts->m_choices[MotorParts::PART_FINAL_DRIVE] - 1;
  *stand->m_steppers[k]->m_var =
      (u8)motor->m_config.m_setups[MotorConfig::SETUP_PLAYER].m_finalDrive;
  ActionPignon(scene, SceneAction::WHY_STEPPED, stand->m_steppers[k]);
  k++;
  stand->m_steppers[k]->m_max =
      motor->m_config.m_parts->m_choices[MotorParts::PART_WHEEL] - 1;
  *stand->m_steppers[k]->m_var =
      (u8)motor->m_config.m_setups[MotorConfig::SETUP_PLAYER].m_wheel;
  ActionPignon(scene, SceneAction::WHY_STEPPED, stand->m_steppers[k]);
  stand->m_setup = motor->m_config.m_setups[MotorConfig::SETUP_PLAYER];
  stand->m_recompute = 1;
}

/* Going back: the setup as the page opened put back. */
void StandPage::BdVitesseClose(Scene *scene, int forward) {
  ScenePage *page;
  StandPage *stand;
  Motor *motor;

  page = scene->View();
  stand = (StandPage *)page->m_data;
  motor = stand->m_motor;
  if (!forward) {
    motor->m_config.m_setups[MotorConfig::SETUP_PLAYER] = stand->m_setup;
  }
}

void StandPage::BdVitesseHandle(Scene *scene) {
  if (scene->m_page->m_data) {
    ((StandPage *)scene->m_page->m_data)->UpdateGearing(scene);
  }
}

void StandPage::ActionPignon(Scene *scene, int why, Widget *widget) {
  WidgetStepper *stepper = (WidgetStepper *)widget;
  int position = (*stepper->m_var * ONE) / (stepper->m_max - stepper->m_min);
  Cobjet *object = stepper->m_object;
  StandPage *stand = (StandPage *)scene->m_page->m_data;
  Vector3 translation;

  translation.Set(*object->m_matp->Trans());
  // the slider's knob moved along its 3234 units, centred
  translation.vx = position * 3234 / ONE - 1617;
  object->m_matp->t[0] = translation.vx;
  object->m_matp->t[1] = translation.vy;
  object->m_matp->t[2] = translation.vz;
  stand->m_recompute = 1;
}

// The speed graph: the frame, both rows of ticks and the curve with its draw
// modes in the original's order. Every packet is a block-local of its own (the
// frame's, the ticks', the curve's line and draw mode, group D73) and the
// switch's 1 a variable set among the frame's stores (group D66).
void StandPage::BdVitesseDraw(Scene *scene) {
  ScenePage *page = scene->m_page;
  StandPage *stand = (StandPage *)page->m_data;
  short corners[4]; // the two corners' screen positions
  int x0, y0, x1, y1, lastX, lastY, width, height, rowTicks, x, y, curveHeight;
  int one; // the switch's case 1 (below)

  if (stricmp(page->m_name, gMenuBdVitesseName)) {
    return;
  }
  Cobjet::ScreenPosition(&gCamera->m_view, stand->m_graphCorner0,
                         (long *)&corners[0]);
  Cobjet::ScreenPosition(&gCamera->m_view, stand->m_graphCorner1,
                         (long *)&corners[2]);
  x0 = corners[0];
  y0 = corners[1];
  x1 = corners[2];
  y1 = corners[3];
  width = x1 - x0;
  height = y0 - y1;
  lastX = x0;
  lastY = y0;
  if (!width) {
    return;
  }
  if (!height) {
    return;
  }
  u32 *frame =
      (u32 *)gPacketNext; // the frame's packet, a block-local (group D73)
  frame[0] = 0x05000000;  // the tag: a polyline's 5 words
  // The last word stored second: the 0x55555555 is then built first, in $a1,
  // and the packet takes $a2, as the original (group D82)
  frame[5] = GPU_POLYLINE_END;
  frame[1] = (GPU_LINE_F3 << GPU_CODE_SHIFT | 0xFF00); // green
  frame[2] = XY(x0, y1);
  one = 1;
  frame[3] = XY(x0, y0);
  frame[4] = XY(x1, y0);
  ADD_PRIM(gOt + 1, gPacketNext);
  KEEP_LIVE(one);
  gPacketNext += 0x18; // the polyline's 6 words
  // the ticks up the side: every 100 km/h (50 for the second bank, up to
  // 150), and five across
  switch (stand->m_bankWord) {
  case 0:
    rowTicks = 4;
    break;
  case 1:
    rowTicks = 3;
    break;
  case 2:
    rowTicks = 2;
    break;
  }
  for (x = y1; x < y0; x += height / rowTicks) {
    u32 *tick = (u32 *)
        gPacketNext; // each row's tick in a block-local: the original's $a0

    tick[0] = 0x03000000; // the tag: a line's 3 words
    tick[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFF00);
    tick[2] = XY(x0 - 2, x);
    tick[3] = XY(x0 + 2, x);
    // The link as a plain block: the do's NOTE_INSN_LOOP_END made the divide
    // after it a scheduling barrier, so the step's copy went before it (group
    // D82)
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x10; // the line's 4 words
  }
  for (x = x0; x < x1; x += width / 5) {
    u32 *tick = (u32 *)
        gPacketNext; // each row's tick in a block-local: the original's $a0

    tick[0] = 0x03000000;
    tick[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFF00);
    tick[2] = XY(x, y0 - 2);
    tick[3] = XY(x, y0 + 2);
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x10;
  }
  {
    int sampleStep =
        STAND_PAGE_SPEED_SAMPLES * ONE / width; // 4.12 samples per pixel
    int speedPerPixel = (stand->m_graphTop - stand->m_graphBottom) / height;

    for (x = x0; x < x1; x += 16) {
      curveHeight = (stand->m_speeds[(x - x0) * sampleStep / ONE] -
                     stand->m_graphBottom) /
                    speedPerPixel;
      y = y0 - curveHeight;
      u32 *line = (u32 *)gPacketNext; // the line's packet: the original's $a1
      line[0] = 0x03000000;
      line[1] = ((GPU_LINE_F2 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | 0xFFFF);
      line[2] = XY(lastX, lastY);
      line[3] = XY(x, y);
      ADD_PRIM(gOt + 1, gPacketNext);
      // The draw mode's packet: its first word stored before the step and the
      // second after it, through the stepped pointer (the original's $v1, no
      // copy for the + 4)
      u32 *drawMode = (u32 *)gPacketNext;
      drawMode[4] = 0x01000000; // the tag: one word
      drawMode += 4;
      drawMode[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                     1 << GPU_DRAW_RATE_SHIFT);
      {
        unsigned long *ot = gOt + 1;

        gPacketNext = (u8 *)drawMode;
        ADD_PRIM(ot, gPacketNext);
      }
      // A workaround: the last step is a load of gPacketNext that reload_cse
      // makes a copy of $v1 (addu $v0, $v1, $zero). OPAQUE(q2) makes cse2
      // forget that gPacketNext holds q2, so the load survives it; the asm is
      // then dead and flow deletes it before reload. lx = x first: sched1 then
      // puts the load after it and the load's pseudo takes $v0 (group D82).
      OPAQUE(drawMode);
      lastX = x;
      gPacketNext += sizeof(DR_TPAGE);
      lastY = y;
    }
  }
}

// A speed's line in StandPage::ShowStats, written twice and stored once
char gMenuSpeedRangeFormat[] = "0 - %d %s";

// A time in hundredths as seconds and hundredths, or none (its two formats
// stored once, though it's inlined four times)
inline void StandPage::ShowTime(int line, int time) {
  if (time) {
    sprintf(m_measureTexts[line]->m_letters, "%d.%02ds", time / 100,
            time % 100);
  } else {
    sprintf(m_measureTexts[line]->m_letters, "-.-");
  }
}

/* The run's measures, sampled from its speeds, in tenths, then shown. */
void StandPage::ShowStats(Scene *scene) {
  StandPage *stand = (StandPage *)scene->m_page->m_data;
  Motor *motor = stand->m_motor;
  MotorStats *stats;
  int dist1Speed;
  char *label;

  motor->m_config.ApplySetup(motor->m_setup, motor);
  motor->SimAccel(stand->m_speeds, STAND_PAGE_SPEED_STEP,
                  STAND_PAGE_SPEED_SAMPLES);
  stats =
      &stand->m_stats[stand->m_bankWord + gGameState.m_settings.m_speedUnits *
                                              STAND_PAGE_BANK_COUNT];
  stats->m_speed1Time = 0;
  stats->m_speed2Time = 0;
  stats->m_dist1Time = 0;
  stats->m_dist2Time = 0;
  stats->m_topSpeedTime = 0;
  stats->m_rangeTime = 0;
  motor->RunStats(stand->m_speeds, STAND_PAGE_SPEED_STEP,
                  STAND_PAGE_SPEED_SAMPLES, stats);
  // the times in milliseconds, shown in hundredths
  stats->m_speed1Time /= 10;
  stats->m_speed2Time /= 10;
  stats->m_dist1Time /= 10;
  stats->m_dist2Time /= 10;
  stats->m_topSpeedTime /= 10;
  stats->m_rangeTime /= 10;
  sprintf(stand->m_measureTexts[MEASURE_SPEED1]->m_letters,
          gMenuSpeedRangeFormat, stats->m_speed1,
          gTexts->Get(stand->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
  stand->ShowTime(MEASURE_SPEED1_TIME, stats->m_speed1Time);
  sprintf(stand->m_measureTexts[MEASURE_SPEED2]->m_letters,
          gMenuSpeedRangeFormat, stats->m_speed2,
          gTexts->Get(stand->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
  stand->ShowTime(MEASURE_SPEED2_TIME, stats->m_speed2Time);
  stand->ShowTime(MEASURE_DIST1_TIME, stats->m_dist1Time);
  stand->ShowTime(MEASURE_DIST2_TIME, stats->m_dist2Time);
  sprintf(stand->m_measureTexts[MEASURE_RANGE]->m_letters, "%d - %d %s",
          stats->m_rangeLo, stats->m_rangeHi,
          gTexts->Get(stand->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
  stand->ShowTime(MEASURE_RANGE_TIME, stats->m_rangeTime);
  // The original's format has a 0 flag a string doesn't take: called through
  // its address, which -Wall's format check doesn't follow (the same call)
  (&sprintf)(
      stand->m_measureTexts[MEASURE_TOP_SPEED]->m_letters, "%d %02s",
      SpeedInUnits(stats->m_topSpeed),
      gTexts->Get(stand->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
  if (stats->m_topSpeedTime) {
    label = gTexts->Get(stand->m_topSpeedLabel);
    sprintf(stand->m_measureTexts[MEASURE_TOP_SPEED_TIME]->m_letters,
            "%s %d.%02ds", label, stats->m_topSpeedTime / 100,
            stats->m_topSpeedTime % 100);
  } else {
    sprintf(stand->m_measureTexts[MEASURE_TOP_SPEED_TIME]->m_letters, "%s -.-",
            gTexts->Get(stand->m_topSpeedLabel));
  }
  dist1Speed = SpeedInUnits(stats->m_dist1Speed);
  sprintf(stand->m_measureTexts[MEASURE_DIST1_SPEED]->m_letters, "%s %d %s",
          gTexts->Get(stand->m_dist1Label), dist1Speed,
          gTexts->Get(stand->m_unitTexts[!gGameState.m_settings.m_speedUnits]));
}

/* The view's four items shown (flag 2) or hidden, and its layout's two
 * values set to match. */
void StandPage::ShowPits(ScenePage *page, int shown) {
  StandPage *stand = (StandPage *)page->m_data;

  if (shown) {
    stand->m_pitsWidgets[0]->m_object->m_flags |= Cobjet::FLAG_SHOWN;
    stand->m_pitsWidgets[1]->m_object->m_flags |= Cobjet::FLAG_SHOWN;
    stand->m_pitsObjects[0]->m_flags |= Cobjet::FLAG_SHOWN;
    stand->m_pitsObjects[1]->m_flags |= Cobjet::FLAG_SHOWN;
    page->m_groups[1].m_lists->m_count = 0;
    page->m_groups[0].m_lists->m_count = 2;
    page->GroupShow(0, 3, 0, 1, -1, 0);
  } else {
    stand->m_pitsWidgets[0]->m_object->m_flags &= ~Cobjet::FLAG_SHOWN;
    stand->m_pitsWidgets[1]->m_object->m_flags &= ~Cobjet::FLAG_SHOWN;
    stand->m_pitsObjects[0]->m_flags &= ~Cobjet::FLAG_SHOWN;
    stand->m_pitsObjects[1]->m_flags &= ~Cobjet::FLAG_SHOWN;
    page->m_groups[1].m_lists->m_count = stand->m_listCount;
    page->m_groups[0].m_lists->m_count = 0;
  }
}

void StandPage::Handle(Scene *scene) {
  ScenePage *page = scene->m_page;
  StandPage *stand = (StandPage *)page->m_data;

  if (stricmp(page->m_name, "Stand")) {
    return;
  }
  if (stand->m_pitsShown) {
    if (stand->m_pitsYes) {
      StandPage *sameStand = (StandPage *)page->m_data;
      MenuVars *menuVars = &((MenuVarBuf *)scene->m_varBuf)->m_menu;

      sameStand->m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER] =
          sameStand->m_motor->m_config.m_setups[MotorConfig::SETUP_DEFAULT];
      menuVars->m_tiresType =
          (u8)sameStand->m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER]
              .m_tyres;
      menuVars->m_suspensionType =
          (u8)sameStand->m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER]
              .m_suspension;
      ShowStats(scene);
      ShowPits(page, 0);
      sameStand->m_pitsShown = 0;
    } else if (stand->m_pitsNo) {
      ShowPits(page, 0);
      stand->m_pitsShown = 0;
    }
    scene->SetButtonImage();
  } else if (stand->m_clearAsked) {
    ShowPits(page, 1);
    stand->m_pitsShown = 1;
    scene->SetButtonImage();
  }
  stand->m_clearAsked = 0;
  stand->m_pitsYes = 0;
  stand->m_pitsNo = 0;
}

/* The view's record picked by the mode, the track's laps and the
 * player, its name the saved one; then the view's items hidden. */
void StandPage::Open(Scene *scene, int) {
  ScenePage *page = scene->m_page;
  MenuVars *menuVars = &((MenuVarBuf *)scene->m_varBuf)->m_menu;
  StandPage *stand = (StandPage *)page->m_data;
  TrackClassTable bankTable = gSetupBankByClass[0];

  if (!stand->m_motor) {
    Motor *motor = stand->m_motors;
    int bank =
        bankTable.m_byClass
            [Singleton<TrackList>::Get()->m_tracks[gGameState.m_track].m_class -
             1];

    stand->m_bankWord = bank;
    motor += gGameState.m_p1Bike + gGameState.m_bike * 8 + bank * 16;
    stand->m_motor = motor;
    motor->m_config.m_setups[MotorConfig::SETUP_PLAYER] =
        *gGameState.CurrentSetup();
    menuVars->m_tiresType =
        (u8)stand->m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER]
            .m_tyres;
    menuVars->m_suspensionType =
        (u8)stand->m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER]
            .m_suspension;
    Music::Play(3, 1);
    motor->m_setup = MotorConfig::SETUP_PLAYER;
    stand->m_listCount = page->m_groups[1].m_lists->m_count;
  }
  stand->m_clearAsked = 0;
  stand->m_pitsYes = 0;
  stand->m_pitsNo = 0;
  stand->m_pitsShown = 0;
  ShowPits(page, 0);
  ShowStats(scene);
}

void StandPage::Close(Scene *scene, int forward) {
  ScenePage *page;
  StandPage *stand;
  MenuVars *menuVars;

  page = scene->View();
  menuVars = &((MenuVarBuf *)scene->m_varBuf)->m_menu;
  stand = (StandPage *)page->m_data;
  ShowPits(page, 0);
  if (!forward) {
    MotorSetup *setup;

    stand->m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER].m_tyres =
        menuVars->m_tiresType;
    stand->m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER].m_suspension =
        menuVars->m_suspensionType;
    setup = gGameState.CurrentSetup();
    *setup = stand->m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER];
    stand->m_motor = 0;
    Music::Play(11, 1);
  }
}

void StandPage::ActionPitsYes(Scene *scene, int why, Widget *) {
  StandPage *stand = (StandPage *)scene->m_page->m_data;

  if (why == SceneAction::WHY_PRESSED) {
    stand->m_pitsYes = 1;
  }
}

void StandPage::ActionPitsNo(Scene *scene, int why, Widget *) {
  StandPage *stand = (StandPage *)scene->m_page->m_data;

  if (why == SceneAction::WHY_PRESSED) {
    stand->m_pitsNo = 1;
  }
}

void StandPage::ActionClear(Scene *scene, int why, Widget *) {
  StandPage *stand = (StandPage *)scene->m_page->m_data;

  if (why == SceneAction::WHY_PRESSED) {
    stand->m_clearAsked = 1;
  }
}

/* A guest: a world page's handler (WorldPage's others are worldpage.cpp's,
 * another object), among the menus' pages, where the original has it. */

/* The record set up for the current track (gGameState.m_track): its number in
 * the screen and the record, its value from the table by the track's laps, an
 * entry's line printed into the screen's text. */
// The record's address is kept in one saved register, as the original's: varBuf
// is cleared after the first call (a dead store, deleted later), so CSE
// forgets that menuVars is varBuf + 8. Otherwise it rewrites its address as
// varBuf + 8, and varBuf is kept in a saved register of its own.
void WorldPage::SrChampPreOpen(Scene *scene, int) {
  u8 *varBuf = scene->m_varBuf;
  MenuVars *menuVars = (MenuVars *)(varBuf + 8);
  ScenePage *page = scene->m_page;
  WorldPage *world = (WorldPage *)page->m_data;
  GameSettings *settings = (GameSettings *)scene->m_shared;

  scene->SaveState();
  varBuf = 0;
  if (settings->m_restartMenu != 5) {
    Race::SettingsFromMenu();
  }
  Race::ChooseTrack();
  if (world) {
    TrackClassTable bankTable = gChampSetupBankByClass[0];
    Championship *champ;
    ChampProgress *progress;
    ChampStage *stage;

    menuVars->m_curSelectTrack = world->m_next = gGameState.m_track;
    world->m_shown = -1;
    menuVars->m_nMotos =
        bankTable.m_byClass
            [Singleton<TrackList>::Get()->m_tracks[gGameState.m_track].m_class -
             1];
    champ = Championship::Current();
    progress = ChampProgress::Current();
    stage = champ->m_stages + progress->m_stage;
    sprintf(page->ObjectText(gMenuTrackItem)->m_letters, gMenuRaceCountFormat,
            progress->m_race + 1, stage->m_races);
    menuVars->m_nMotosType = gGameState.m_bike + menuVars->m_nMotos * 2;
  }
}

// The record's address in one saved register through varBuf cleared after the
// first call, as WorldPage::SrChampPreOpen; the pad read before the screen.
void WorldPage::SrSinglePreOpen(Scene *scene, int) {
  u8 *varBuf = scene->m_varBuf;
  MenuVars *menuVars = (MenuVars *)(varBuf + 8);
  GameSettings *settings = (GameSettings *)scene->m_shared;
  WorldPage *world = (WorldPage *)scene->m_page->m_data;

  scene->SaveState();
  varBuf = 0;
  if (settings->m_restartMenu != 5) {
    Race::SettingsFromMenu();
  }
  Race::ChooseTrack();
  if (world) {
    TrackClassTable bankTable = gChampSetupBankByClass[0];

    menuVars->m_curSelectTrack = world->m_next = gGameState.m_track;
    world->m_shown = -1;
    menuVars->m_nMotos =
        bankTable.m_byClass
            [Singleton<TrackList>::Get()->m_tracks[gGameState.m_track].m_class -
             1];
    menuVars->m_curSelectTrack = world->m_next = gGameState.m_track;
    menuVars->m_nMotosType = gGameState.m_bike + menuVars->m_nMotos * 2;
  }
}

void FirstPage::Open(Scene *scene, int) {
  scene->m_timeLimit = SECONDS(20);
  scene->m_time = 0;
  scene->m_flags &= ~Scene::FLAG_BUTTONS;
}

void FirstPage::Disp(Scene *scene) {
  if (!scene->m_state) {
    BsPicture *picture = (BsPicture *)Vrm::s_table[112];
    char *buffer = new char[0x7000];
    WorkBuf work;

    work.Set(buffer, 0x7000);
    work.DecodePicture(picture, 1, 0, gDrawBuffer << 8, 0);
    if (buffer) {
      delete[] buffer;
    }
  }
  scene->ClearHistory();
}

void FirstPage::Close(Scene *scene, int) {
  scene->SaveState();
  scene->m_timeLimit = SCENE_NO_TIME_LIMIT;
  scene->m_time = 0;
  Music::Stop(1);
}

/* Guests: the card task's reading page (CardTask's other methods are
 * cardpages.cpp's, another object), where the original has them. */
void CardTask::LectureOpen(Scene *scene, int) {
  CardTask *task = (CardTask *)scene->m_page->m_data;

  task->StartupBegin();
  task->Init(gCardTaskName, 0, gGameStatePtr, GAME_STATE_SAVE_SIZE);
}

void CardTask::LectureClose(Scene *scene, int) {
  ScenePage *page;
  CardTask *task;
  GameSettings *settings;

  page = scene->View();
  task = (CardTask *)page->m_data;
  settings = (GameSettings *)scene->m_shared;
  if (task->m_done) {
    Display *display;

    memcpy(gGameStatePtr, task->Data(), GAME_STATE_SAVE_SIZE);
    scene->SetState((int *)&task->Data()->m_settings, sizeof(GameSettings),
                    (u32)-1, 1, 1);
    display = gDisplay;
    display->m_x = task->Data()->m_settings.m_screenX;
    display->m_y = task->Data()->m_settings.m_screenY;
    display->ApplySettings();
    settings->m_sound.Apply();
  }
  task->StartupEnd();
  settings->m_pageButton[2] = 0; // nBPOptions
  settings->m_pageButton[0] = 0; // nBPStart
  Music::Play(11, 1);
  scene->ClearHistory();
  scene->m_flags |= Scene::FLAG_BUTTONS;
  Sfx::Play(12, VOLUME(100));
}

void NewChampPage::ActionClear(Scene *scene, int why, Widget *) {
  GameSettings *settings = (GameSettings *)scene->m_shared;
  u32 i;

  if (why == SceneAction::WHY_PRESSED) {
    settings->m_thirdChamp = 0;
    for (i = 0; i < sizeof(settings->m_champ) / sizeof(*settings->m_champ);
         i++) {
      settings->m_champ[i].m_stage = 0;
      settings->m_champ[i].m_race = 0;
      settings->m_champ[i].m_place[0] = 0;
      settings->m_champ[i].m_place[1] = -1;
      settings->m_champ[i].m_place[2] = -1;
    }
  }
}

/* A script's cheat: its code looked up in gCheatSeqs's list, then the
 * matching effect (or a debug flag toggled), and a flash. */
void StartPage::CheatKey(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  ScenePage *page;
  GameSettings *settings;
  int cheat;

  page = scene->View();
  settings = (GameSettings *)scene->m_shared;
  cheat = KeySeq::Feed(ev->held, gCheatSeqs, gCheatSeqCount, -1);
  if (cheat != -1) {
    switch (cheat) {
    case GameState::CHEAT_ALL_TRACKS: {
      int i;

      for (i = 0; i < 18; i++) {
        settings->m_tracks[i] = 1; // the tracks, then the first 7 flags
      }
      break;
    }
    case GameState::CHEAT_BONUS_BIKES:
      settings->m_flags[7] = 1; // Valid500Speed
      settings->m_flags[8] = 1; // Valid250Dirt
      break;
    case GameState::CHEAT_ALL_STAGES: {
      u32 i;

      for (i = 0; i < sizeof(settings->m_champ) / sizeof(*settings->m_champ);
           i++) {
        settings->m_champ[i].m_stage = 0;
        settings->m_champ[i].m_race = 0;
        settings->m_champ[i].m_place[0] = 0;
        settings->m_champ[i].m_place[1] = 0;
        settings->m_champ[i].m_place[2] = 0;
      }
    }
    case GameState::CHEAT_WORLD_TOUR:
      settings->m_thirdChamp = 1;
      break;
    case GameState::CHEAT_END_CINE:
      scene->m_flags |= Scene::FLAG_LEAVE;
      ((CModuleMenu *)module)->m_endCineCheat = 1;
      break;
    default:
      gGameState.m_cheats ^= 1 << cheat;
      break;
    }
  }
  if (page->m_layerSet && cheat != -1) {
    int dim = RGB(0xDF, 0xDF, 0xDF);
    int bright = RGB(0xFF, 0xFF, 0xFF);
    SceneLayer *layer = &scene->m_layer;

    scene->m_layer.m_from[1].w = bright;
    scene->m_layer.m_from[2].w = bright;
    scene->m_layer.m_from[0].w = dim;
    scene->m_layer.m_from[3].w = dim;
    layer->m_fadeTime = SECONDS(1) / 2;
    layer->m_fade = 0;
    Sfx::Play(6, VOLUME(100));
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
int gCheatSeqCount = sizeof(gCheatSeqs) / sizeof(*gCheatSeqs);
char gCardTaskName[5] = "MRWT";

/* The old chunk_70's head: the start page, the menus' bindings and the
 * settings' table, built by the static initializer that ends the file
 * (docs/matching/issue-71-langimg-chunk70.md) */

// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss";
// gMenuData aligned to 8)

void StartPage::Handle(Scene *scene) {
  ScenePage *page = scene->m_page;
  Widget *twoPlayers;
  WidgetList *list;
  int padCount;

  if (stricmp(page->m_name, "Start")) {
    return;
  }
  twoPlayers = page->FindWidget("B2");
  list = page->GroupList(1, 0);
  padCount = Input::CountPads();
  if (padCount != 2) {
    ((WidgetWord *)twoPlayers)->m_state = 0;
    ((WidgetWord *)twoPlayers)->m_greyed = 1;
    if (list->m_focus == 2) { // B2 focused
      list->FocusPrev(scene);
    }
    ((CobjetVFonts *)twoPlayers->m_object)->m_colour = twoPlayers->m_grey;
  } else {
    ((WidgetWord *)twoPlayers)->m_state = WIDGET_STATE_PRESSABLE;
    ((WidgetWord *)twoPlayers)->m_greyed = 0;
    if (list->m_focus != 2) {
      ((CobjetVFonts *)twoPlayers->m_object)->m_colour = RGB(0x7F, 0x7F, 0x7F);
    }
  }
}

void StartPage::Draw(Scene *) {
  if (gGameState.m_cheats & (1 << GameState::CHEAT_BUILD_TEXT)) {
    char *text = "Beta V 0.50e \nAug 25 2000-17:01:47.";
    Font *font = gFontTable->Key(1);

    Font::s_flags = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_BOTTOM;
    font->DrawText(text, 0x100, 0x100);
  }
}

void StartPage::Start(Scene *scene, int) {
  scene->SetKey(Scene::KEY_ANY, 0, CheatKey);
}

void BonusPage::Open(Scene *, int) {
  int track;

  if (gGameState.m_raceVarBonus == 1 || gGameState.m_raceVarBonus == 4) {
    track = 0x13;
  } else {
    track = 0x12;
  }
  Music::Play(track, 0);
}

void TimeAttackPage::Open(Scene *scene, int) { scene->m_light = 0x85; }

void TimeAttackPage::Close(Scene *scene, int) { scene->m_light = 0x84; }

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
  SceneBindings *bindings = new SceneBindings;

  bindings->m_hooks = gMenuHooks;
  bindings->m_hookCount = sizeof(gMenuHooks) / sizeof(*gMenuHooks);
  bindings->m_actions = gMenuActions;
  bindings->m_actionCount = sizeof(gMenuActions) / sizeof(*gMenuActions);
  bindings->m_callbacks = gMenuCallbacks;
  bindings->m_callbackCount = sizeof(gMenuCallbacks) / sizeof(*gMenuCallbacks);
  bindings->m_data = gMenuData;
  bindings->m_dataCount = 0xF; // gMenuData's 15 (defined below, unsized here)
  gMenuBindings = bindings;
}

void CModuleGameMenu::BindingsInit(void) {
  SceneBindings *bindings = new SceneBindings;

  bindings->m_hooks = gOptionHooks;
  bindings->m_hookCount = 1;
  bindings->m_actions = gOptionActions;
  bindings->m_actionCount = 2;
  bindings->m_callbacks = gOptionCallbacks;
  bindings->m_callbackCount = 1;
  bindings->m_data = gOptionData;
  bindings->m_dataCount = 1;
  gOptionBindings = bindings;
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
    {"WORLD", Singleton<WorldPage>::Get()},
    {"LOAD", gLoadPage},
    {"SAVE", gSavePage},
    {"CONFIGURATION", Singleton<ConfigPage>::Get()},
    {"BDVITESSE", Singleton<StandPage>::Get()},
    {"CURVE", Singleton<StandPage>::Get()},
    {"STAND", Singleton<StandPage>::Get()},
    {"LECTURE", gLoadPage},
    {"SRCHAMP", Singleton<WorldPage>::Get()},
    {"SRSINGLE", Singleton<WorldPage>::Get()},
    {"DRAGSTER", Singleton<WorldPage>::Get()},
    {"TRIAL", Singleton<WorldPage>::Get()},
    {"TRAFFIC", Singleton<WorldPage>::Get()},
};

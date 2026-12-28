#ifndef LANGIMG_MENUPAGES_H
#define LANGIMG_MENUPAGES_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/gamestate.h"
#include "langimg/menu.h"
#include "langimg/motor.h"
#include "langimg/scene.h"

// The menus' own pages (chunks 69-71): the code the menus' scene binds by name
// (scene.h's SceneBindings: the main menus' table, gMenuBindings, and the
// in-game options', gOptionBindings), and the memory card pages' task, a page's
// data (ScenePage::m_data) on the load, save and start-up load pages.

extern "C" {
// The main menus' own script variables (the scene's m_varBuf + 8, and
// m_varSaved + 8 their copy as the page opened)
struct MenuVars {
  int m_00; // the track (STAND, set from gGameTrack)
  int m_04;
  int m_08; // MOTOS compares it with its page's m_08 (its close sets the copy's
            // to 1)
  int m_0C; // STAND: the setup bank (by the track's class); MOTOS sets it too
  int m_10; // STAND: gGameBike plus twice the bank; MOTOS: a count it
            // multiplies by
  u8 m_14[4];
  int m_padLayouts[2]; // 0x18: CONFIGURATION: the players' buttons' layouts
                       // being chosen
  u8 m_20[0x24];
  int m_44; // the second setup's tyres
  int m_48; // and suspension
};
// The scene's variables' buffer (Scene::m_varBuf): two words, then the menu's
struct MenuVarBuf {
  int m_00[2];
  MenuVars m_menu;
};

// The STAND (the pits), BDVITESSE (the gearing's speed graph) and CURVE (the
// engine's power curve, chunk_68b) pages' data (their ScenePage::m_data,
// D_800C92C4)
struct StandPage {
  Motor *m_motors;    // by setup bank, bike and (gGameP1Bike) the series
  Motor *m_04;        // the player's (set as STAND opens)
  MotorSetup m_setup; // the player's setup, as the page opened
  u8 m_13;
  union {
    short m_14;
    int m_14w; // the track's setup bank, read as a word by StandShowStats and
               // the CURVE page
  };
  int m_18;
  u8 m_1C[0x14];
  CobjetText *m_30;
  u8 m_34[0x1C];
  CobjetText *m_50;
  u8 m_54[8];
  WidgetStepper *m_5C[8]; // the setup's steppers
  u8 m_7C[0x14];
  CobjetText *m_90;
  CobjetText *m_94;
  Widget *m_98; // its state set (WidgetWord)
  void *m_9C;   // the graph's corners' objects
  void *m_A0;
  Cobjet *m_A4;
  int m_curveMaxX; // 0xA8: the CURVE graph's bounds (engine speed, power)
  int m_curveMaxY;
  int m_curveMinX;
  int m_curveMinY;
  int m_B8[0x21]; // the speeds sampled
  int m_13C;
  int m_140;
  u8 m_144[0x1EB4];
  MotorStats m_1FF8[6];      // per track and units
  WidgetStepper *m_engine;   // 0x2160: the CURVE page's engine choice (from 1)
  Cobjet *m_curveCorners[2]; // the graph's corners
  CobjetText *m_curvePower;  // 0x216C: the peak's power, in hp
  CobjetText *m_curveRpm;    // and engine speed
  CobjetText *m_curveRedline;
  int m_graphTop;         // the graph's top value
  int m_graphBottom;      // its bottom value
  CobjetText *m_2180[11]; // the measures' lines
  int m_21AC[2];          // the units' names, kph and mph
  int m_21B4;
  u8 m_21B8[4];
  int m_21BC;
  Widget *m_21C0;
  Widget *m_21C4;
  Cobjet *m_21C8;
  Cobjet *m_21CC;
  short m_21D0;
  u8 m_21D2[2];
  int m_21D4;
  int m_21D8;
  int m_21DC;
  int m_21E0;
};

// The CONFIGURATION page's data (its ScenePage::m_data, D_800C8DCC): the pad
// buttons' images (MenuConfigurationSetImages), the objects showing each
// player's buttons, pad and vibration, and its pad's type
struct ConfigPage {
  int m_images[24];           // the buttons' textures (gVrmTable's)
  CobjetText *m_buttons[20];  // 0x60: ten per player, a button's image each
  CobjetText *m_padType[2];   // 0xB0: the pad's image (m_padImages')
  CobjetText *m_padNumber[2]; // 0xB8
  Cobjet *m_buttonsShown[2];  // 0xC0: its flag 2 the buttons shown
  Cobjet *m_vibration[2][2];  // 0xC8: shown when the pad can vibrate
  WidgetStepper *m_layout[2]; // 0xD8: the buttons' layout chosen
  int m_padTypes[2];          // 0xE0: 4 digital, 7 analog
  int m_padImages[3];         // 0xE8: digital, analog, none
  int m_vibrationTime[2];     // 0xF4: frames left
};

// A message of the card pages: its text id
struct CardText {
  u16 m_text;
  u16 m_02;
};

// The memory card pages' task (a page's data): a save or a load stepped each
// frame by the card's results, with its messages, its gauge and two buttons
struct CardTask {
  int m_state;    // its step (by the task: 0 idle, 1 the card checked, ...)
  int m_retries;  // 0x04: the request sent again, up to 6 times
  int m_result;   // 0x08: CardUpdate's last
  int m_progress; // 0x0C: CardUpdate's out, in thousandths (the gauge)
  int m_timer;    // 0x10: frames, for the messages shown
  short m_done;   // 0x14: the save or load done
  short m_failed; // 0x16
  CobjetText *m_message; // 0x18: its text id the message's
  u8 m_1C[8];
  Cobjet *m_box;        // 0x24: the message's box, shown with its flag 2
  Widget *m_buttons[2]; // 0x28: the two answers (m_answer 1 and 2)
  int *m_30;            // a widget's first word: its state cleared
  u8 *m_buffer;         // 0x34: the save's data at 0x400 (a GameState)
  int m_size;           // 0x38
  char *m_name;         // 0x3C: the file's
  int m_title;          // 0x40: the save's title (CardRequestSave's)
  Scene *m_scene;       // 0x44
  u8 m_48[4];
  int *m_answer;      // 0x4C: 1 or 2 when a button's pressed
  CardText *m_texts;  // 0x50: by message
  int m_running;      // 0x54: the start-up load runs
  ScenePage *m_after; // 0x58: the page shown after the start-up load
  CobjetText *m_5C;   // its text id set too (the start-up load's)
};

extern SceneBindings
    *gMenuBindings; // the main menus' (made by MenuBindingsInit)
extern SceneBindings
    *gOptionBindings; // the in-game options' (OptionBindingsInit)

// chunk_70
// The menu's music started at the options' volume, or stopped (each frame)
void SndPreviewUpdate(void);
void MenuBindingsInit(void);
void OptionBindingsInit(void);
void MenuBindingsFree(void);
void OptionBindingsFree(void);
void CardStartupBegin(CardTask *t);
void CardStartupEnd(CardTask *t);
void *CardTaskInit(CardTask *t, char *name, int title, void *data, int size);
GameState *CardTaskData(CardTask *t);
void CardTaskFree(CardTask *t);
void CardTaskReset(CardTask *t);
void CardTaskDrawGauge(CardTask *t);
void CardSaveUpdate(CardTask *t);
}

#endif

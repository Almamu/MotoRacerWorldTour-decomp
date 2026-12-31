#ifndef LANGIMG_MENUPAGES_H
#define LANGIMG_MENUPAGES_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/gamestate.h"
#include "langimg/menu.h"
#include "langimg/motor.h"
#include "langimg/picture.h"
#include "langimg/scene.h"
#include <libgpu.h>

// The menus' own pages (chunks 69-71): the code the menus' scene binds by name
// (scene.h's SceneBindings: the main menus' table, gMenuBindings, and the
// in-game options', gOptionBindings), and the memory card pages' task, a page's
// data (ScenePage::m_data) on the load, save and start-up load pages.

// The main menus' own script variables (the scene's m_varBuf + 8, and
// m_varSaved + 8 their copy as the page opened). Named as the menus' files
// (Menu_N.Sdf) name them, after their first two (_CurALSelect,
// _CurALUnSelect): CurSelectTrack, OldSelectTrack, ... (tools/menu_script.py);
// a twenty-first, TempCond, follows, then the shared ones (the GameSettings)
struct MenuVars {
  int m_curSelectTrack; // the track (STAND, set from gGameTrack)
  int m_oldSelectTrack;
  int m_goMotos2Mode; // MOTOS compares it with its page's m_titleModels (its
                      // close sets the copy's to 1)
  int m_nMotos; // STAND: the setup bank (by the track's class); MOTOS sets it
                // too
  int m_nMotosType; // STAND: gGameBike plus twice the bank; MOTOS: a count it
                    // multiplies by
  int m_yesNo;      // the in-game menu's: set, the race is run again
                    // (CModuleMenu::Frame)
  int m_padLayouts[2];    // 0x18 (Joy1, Joy2): CONFIGURATION: the players'
                          // buttons' layouts being chosen
  int m_vitesseCouple[8]; // 0x20: the gearing's ("vitesse": gear)
  int m_powerCurve;
  int m_tiresType;      // the second setup's tyres
  int m_suspensionType; // and suspension
};
// The scene's variables' buffer (Scene::m_varBuf): two words, then the menu's
struct MenuVarBuf {
  int m_pad00[2]; // the scene's two words: nothing reads them through this
  MenuVars m_menu;
};

// The STAND (the pits), BDVITESSE (the gearing's speed graph) and CURVE (the
// engine's power curve, chunk_68b) pages' data (their ScenePage::m_data,
// gStandPage)
struct StandPage {
  Motor *m_motors;    // by setup bank, bike and (gGameP1Bike) the series
  Motor *m_motor;     // the player's (set as STAND opens)
  MotorSetup m_setup; // the player's setup, as the page opened
  union {
    short m_bank;
    int m_bankWord; // the track's setup bank, read as a word by StandShowStats
                    // and the CURVE page
  };
  int m_recompute; // the speed graph to work out (set as BDVITESSE opens)
  // 0x1C: BDVITESSE's texts by stepper (UpdateGearing): the ratio's two
  // numbers (the parts' table's fraction) and, per gear, its top speed; the
  // sixth gear's ([5]) emptied with five gears (MenuBdVitesseOpen)
  CobjetText *m_ratioNum[8];
  CobjetText *m_ratioDen[8];    // 0x3C
  WidgetStepper *m_steppers[8]; // 0x5C: the setup's steppers
  CobjetText *m_topSpeed[6];    // 0x7C
  CobjetText *m_bestSpeed;      // the speed graph's best (UpdateGearing)
  Widget *m_gear6Stepper;       // its state 0 with five gears (WidgetWord)
  Cobjet *m_graphCorner0; // the speed graph's corners' objects (its screen
  Cobjet *m_graphCorner1; // box, MenuBdVitesseDraw)
  Cobjet *m_gear6Object;  // shown (Cobjet::FLAG_SHOWN) with six gears
  int m_curveMaxX; // 0xA8: the CURVE graph's bounds (engine speed, power)
  int m_curveMaxY;
  int m_curveMinX;
  int m_curveMinY;
  int m_speeds[0x21]; // the speeds sampled
  // 0x13C: nothing of this page's (the SR pages' code reading these offsets
  // has a WorldPage)
  u8 m_pad13C[0x1EBC];
  MotorStats m_stats[6];     // by setup bank and units
  WidgetStepper *m_engine;   // 0x2160: the CURVE page's engine choice (from 1)
  Cobjet *m_curveCorners[2]; // the graph's corners
  CobjetText *m_curvePower;  // 0x216C: the peak's power, in hp
  CobjetText *m_curveRpm;    // and engine speed
  CobjetText *m_curveRedline;
  int m_graphTop;                 // the graph's top value
  int m_graphBottom;              // its bottom value
  CobjetText *m_measureTexts[11]; // the measures' lines
  int m_unitTexts[2];             // the units' names, kph and mph
  int m_topSpeedLabel; // the measures' labels' text ids: the top speed's time
  u8 m_pad21B8[4];     // nothing reads them
  int m_dist1Label;    // and the speed at the first distance (StandShowStats)
  // The pits' question's two answers and two objects, shown (flag 2) while it
  // is asked (StandShowPits)
  Widget *m_pitsWidgets[2];
  Cobjet *m_pitsObjects[2];
  int m_listCount; // group 1's list's count, kept while the pits show
  // The pits' questions (StandShowPits): asked (MenuActionClear), answered
  // (MenuActionPitsYes, MenuActionPitsNo: the setup put back), and shown
  int m_clearAsked;
  int m_pitsYes;
  int m_pitsNo;
  int m_pitsShown;

  // Measure k's line: a time in hundredths as seconds and hundredths, or none
  void ShowTime(int k, int v);
  // BDVITESSE's texts and graph from the setup's gearing (each frame)
  void UpdateGearing(Scene *o);
};
extern StandPage *gStandPage; // chunk_68b's, made by the SDF file's load

// The CONFIGURATION page's data (its ScenePage::m_data, gConfigPage): the pad
// buttons' images (MenuConfigurationSetImages), the objects showing each
// player's buttons, pad and vibration, and its pad's type
struct ConfigPage {
  // The pads' types (m_padTypes: the input's, the high nibble of the pad's
  // data)
  enum { PAD_DIGITAL = 4, PAD_ANALOG = 7 };

  int m_images[24];           // the buttons' textures (gVrmTable's)
  CobjetText *m_buttons[20];  // 0x60: ten per player, a button's image each
  CobjetText *m_padType[2];   // 0xB0: the pad's image (m_padImages')
  CobjetText *m_padNumber[2]; // 0xB8
  Cobjet
      *m_buttonsShown[2]; // 0xC0: shown (Cobjet::FLAG_SHOWN) with the buttons
  Cobjet *m_vibration[2][2];  // 0xC8: shown when the pad can vibrate
  WidgetStepper *m_layout[2]; // 0xD8: the buttons' layout chosen
  int m_padTypes[2];          // 0xE0: PAD_*, or another (none)
  int m_padImages[3];         // 0xE8: digital, analog, none
  int m_vibrationTime[2];     // 0xF4: frames left
};
extern ConfigPage *gConfigPage; // chunk_68b's, made by the SDF file's load
// Its images from gVrmTable (CModuleMenu::Start)
void MenuConfigurationSetImages(int *images);

// The WORLD pages' data (and the SR pages', the DRAGSTER, TRIAL and TRAFFIC
// pages'; gWorldPage, 0x144 bytes, made by CModuleMenu::Start): pictures drawn
// in pairs of frames, from four tables of 18 VRM textures, a work buffer and
// two VRAM places
struct WorldPage {
  BsPicture *m_pics[18];     // 0x00
  BsPicture *m_pics2[18];    // 0x48
  PictureMask *m_masks[18];  // 0x90: m_pics' masks
  PictureMask *m_masks2[18]; // 0xD8: m_pics2's
  WorkBuf m_work;            // 0x120: 0x2400 bytes
  int m_x, m_y;              // 0x12C: where in VRAM (gVrmTable's 0x82)
  int m_x2, m_y2;            // 0x134: and the second place (0x83)
  int m_shown;               // 0x13C: the frame drawn (-1: none)
  int m_next;                // 0x140: the frame to draw
};
// The track pages' data (chunk_70b's): made and freed by CModuleMenu::Start and
// CModuleMenu::Destroy
extern WorldPage *gWorldPage;
extern char gMenuIntFormat[]; // "%d"

// A message of the card pages: its text id
struct CardText {
  u16 m_text;
  u16 m_pad02; // nothing reads it
};

// The MOTOS pages' data (their ScenePage::m_data): the title's three texts
// (MenuMotosOpen picks one by the players and m_goMotos2Mode), the lists by
// track of the bikes' class and kind, the setups' digits by kind and class
// (four rows of 32 bytes, a digit by bike), the bikes' list, the bike's
// picture, its eight names and values (texts by bike), and the four digits'
// texts
struct MotosPicture;
struct MotosPage {
  // The title's text models (MenuMotosOpen): with two players, [0] when
  // m_goMotos2Mode is theirs, else [1]; [2] with one
  int m_titleModels[3];
  SceneList *m_classes;        // 0x0C: words, by track
  SceneList *m_types;          // 0x10: words, by track
  SceneList *m_digits[6];      // 0x14: bytes
  Widget *m_list;              // 0x2C: the bike picked
  MotosPicture *m_picture;     // 0x30
  Cobjet *m_names[8];          // 0x34: their first model set
  Cobjet *m_values[8];         // 0x54
  CobjetText *m_title;         // 0x74
  CobjetText *m_digitTexts[4]; // 0x78
  CardText *m_nameTexts;       // 0x88: by bike
  CardText *m_valueTexts;      // 0x8C: by bike, then row
};
// The bike's picture's objects (their classes aren't known): the image's
// rectangle and the picture's own
struct MotosImage {
  u8 m_pad00[0x18]; // nothing of these is read
  RECT *m_rect;     // 0x18
};
struct MotosPicture {
  u8 m_pad00[0x20];    // nothing of these is read
  MotosImage *m_image; // 0x20
  u8 m_pad24[0x58];
  RECT m_rect; // 0x7C
};

// The memory card pages' task (a page's data): a save or a load stepped each
// frame by the card's results, with its messages, its gauge and two buttons
// (CardTask is a placeholder name)
struct CardTask {
  // The task's steps (m_state), the load's and the save's
  enum {
    STATE_IDLE,             // nothing to do (done, failed or cancelled)
    STATE_CHECK,            // the card checked (Reset), then the question
    STATE_LOADING,          // the file loading
    STATE_SAVING,           // the file saving
    STATE_ASK_LOAD,         // "load?" asked
    STATE_ASK_SAVE,         // "save?" asked (no save on the card yet)
    STATE_ASK_OVERWRITE,    // "overwrite?" asked (erased, then saved)
    STATE_ASK_FORMAT,       // "format?" asked (the card isn't formatted)
    STATE_FORMAT,           // the format requested
    STATE_FORMAT_SHOW,      // the format's message shown a frame, then
    STATE_FORMAT_SHOWN,     // another, before STATE_FORMAT
    STATE_UNFORMATTED = 12, // the load's card isn't formatted: wait
    STATE_FORMATTING,       // the card formatting
    STATE_FORMAT_NO_CARD,   // the card taken out while formatting
    STATE_NO_CARD,          // no card: the request cancelled
    STATE_LOAD_FAILED = 17, // the load failed after its retries
    STATE_SAVE_FAILED,      // the save failed after its retries
    STATE_LOADED,           // loaded: its message shown, then back
    STATE_SAVED,            // saved: its message shown, then back
    STATE_FORMATTED         // formatted: its message shown, then the save
  };
  // The buttons' answers (*m_answer)
  enum { ANSWER_NONE, ANSWER_YES, ANSWER_NO };

  int m_state;           // its step (STATE_*)
  int m_retries;         // 0x04: the request sent again, up to 6 times
  int m_result;          // 0x08: Card::Update's last
  int m_progress;        // 0x0C: Card::Update's out, in thousandths (the gauge)
  int m_timer;           // 0x10: frames, for the messages shown
  short m_done;          // 0x14: the save or load done
  short m_failed;        // 0x16
  CobjetText *m_message; // 0x18: its text id the message's
  u8 m_pad1C[8];         // nothing reads them
  Cobjet *m_box;         // 0x24: the message's box, shown with FLAG_SHOWN
  Widget *m_buttons[2];  // 0x28: the two answers (m_answer 1 and 2)
  int *m_widgetState; // a widget's first word: its state (bits 16-19) cleared
                      // (CardTask::ClearWidget)
  u8 *m_buffer;       // 0x34: the save's data at 0x400 (a GameState)
  int m_size;         // 0x38
  char *m_name;       // 0x3C: the file's
  char *m_title;      // 0x40: the save's title (Card::RequestSave's)
  Scene *m_scene;     // 0x44
  u8 m_pad48[4];      // nothing reads them
  int *m_answer;      // 0x4C: 1 or 2 when a button's pressed
  CardText *m_texts;  // 0x50: by message
  int m_running;      // 0x54: the start-up load runs
  ScenePage *m_after; // 0x58: the page shown after the start-up load
  CobjetText
      *m_startupMessage; // the start-up load's message (CardTask::StartupText)

  void StartupBegin();
  void StartupEnd();
  void *Init(char *name, char *title, void *data, int size);
  GameState *Data();
  void Free();
  void Reset();
  void DrawGauge();
  void SaveUpdate();
  void StartupText(int i);
  int StartupUpdate();
  void LoadUpdate();
  void ClearWidget();
  void ShowButtons();
  void HideButtons();
  void HideBox();
  void ShowBox();
  void Message(int i);
  void DrawGaugeAt(int x, int y, int w);
};

// The pages the menus' scripts name (gMenuData), their types unknown
extern void *gMotosPage, *gMotos2Page, *gLoadPage, *gSavePage;
// The main menus' named data (gMenuBindings' m_data): CModuleMenu::Start sets
// their values
extern SceneNamed gMenuData[];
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

// The menus' hooks (SceneHook), actions (SceneAction) and callbacks
// (SceneCallback), taken by address in menupages.cpp's tables: a hook's int
// and an action's Widget unused where unnamed
void MenuDragsterOpen(Scene *m, int);
void MenuTrialOpen(Scene *m, int);
void MenuTrafficOpen(Scene *m, int);
void MenuSrChampPreOpen(Scene *o, int);
void MenuSrSinglePreOpen(Scene *o, int);
void MenuLectureOpen(Scene *o, int);
void MenuLectureClose(Scene *o, int);
void MenuStandOpen(Scene *o, int);
void MenuStandClose(Scene *o, int f);
void MenuCurveOpen(Scene *m, int);
void MenuCurveClose(Scene *m, int b);
void MenuBdVitesseOpen(Scene *o, int);
void MenuBdVitesseClose(Scene *o, int f);
void MenuConfigurationStart(Scene *m, int);
void MenuConfigurationClose(Scene *m, int b);
void MenuFirstPageOpen(Scene *o, int);
void MenuFirstPageClose(Scene *o, int);
void MenuStartStart(Scene *m, int);
void MenuMotosOpen(Scene *m, int);
void MenuMotosClose(Scene *m, int a);
void MenuWorldOpen(Scene *m, int);
void MenuSaveOpen(Scene *m, int);
void MenuSaveClose(Scene *m, int);
void MenuLoadOpen(Scene *m, int);
void MenuLoadClose(Scene *m, int);
void MenuScreenPosStart(Scene *m, int);
void MenuScreenPosClose(Scene *m, int b);
void MenuSoundClose(Scene *m, int b);
void MenuTimeAttackOpen(Scene *m, int);
void MenuTimeAttackClose(Scene *m, int);
void MenuScOpen(Scene *, int);
void MenuOptionClose(Scene *m, int b);
void MenuActionPignon(Scene *o, int a, Widget *w);
void MenuActionClear(Scene *o, int s, Widget *);
void MenuActionPitsYes(Scene *o, int s, Widget *);
void MenuActionPitsNo(Scene *o, int s, Widget *);
void MenuActionVib(Scene *m, int a, Widget *k);
void MenuActionClearChamp(Scene *o, int s, Widget *);
void MenuActionSndCb(Scene *s, int why, Widget *w);
void MenuActionSndMasterCb(Scene *s, int why, Widget *w);
void MenuSrDisp(Scene *m);
void MenuLectureHandle(Scene *m);
void MenuStandHandle(Scene *o);
void MenuCurveDraw(Scene *m);
void MenuBdVitesseDraw(Scene *o);
void MenuBdVitesseHandle(Scene *o);
void MenuConfigurationHandle(Scene *m);
void MenuFirstPageDisp(Scene *o);
void MenuWorldEndDraw(Scene *m);
void MenuWorldDisp(Scene *m);
void MenuMotosHandle(Scene *m);
void MenuMotosDraw(Scene *m);
void MenuSaveDraw(Scene *m);
void MenuSaveHandle(Scene *m);
void MenuLoadDraw(Scene *m);
void MenuLoadHandle(Scene *m);
void MenuSoundHandle(Scene *m);
void MenuStartDraw(Scene *m);
void MenuStartHandle(Scene *m);
void MenuOptionHandle(Scene *m);

#endif

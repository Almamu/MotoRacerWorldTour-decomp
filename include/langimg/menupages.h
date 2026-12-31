#ifndef LANGIMG_MENUPAGES_H
#define LANGIMG_MENUPAGES_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/gamestate.h"
#include "langimg/menu.h"
#include "langimg/motor.h"
#include "langimg/picture.h"
#include "langimg/scene.h"
#include "langimg/singleton.h"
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
  int m_curSelectTrack; // the track (STAND, set from gGameState.m_track)
  int m_oldSelectTrack;
  int m_goMotos2Mode; // MOTOS compares it with its page's m_titleModels (its
                      // close sets the copy's to 1)
  int m_nMotos; // STAND: the setup bank (by the track's class); MOTOS sets it
                // too
  int m_nMotosType;    // STAND: gGameState.m_bike plus twice the bank; MOTOS: a
                       // count it multiplies by
  int m_yesNo;         // the in-game menu's: set, the race is run again
                       // (CModuleMenu::Frame)
  int m_padLayouts[2]; // 0x18 (Joy1, Joy2): CONFIGURATION: the players'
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

#define STAND_PAGE_MEASURE_COUNT 11 // the measures (StandPage::MEASURE_*)
// The stand page's speed samples and banks
#define STAND_PAGE_SPEED_STEP 16      // the speeds sampled every 16 ms
#define STAND_PAGE_SPEED_SAMPLES 2000 // m_speeds' samples (32 seconds)
#define STAND_PAGE_BANK_COUNT 3       // the setup banks (m_bankWord, m_stats)
#define STAND_PAGE_CURVE_POINTS 3 // the engine's curve's (MotorParts::m_curve)
#define STAND_PAGE_CURVE_MAX_X 0x1068  // the graph's bounds: the engine speed's
#define STAND_PAGE_CURVE_MAX_Y 0x1388  // and the power's
#define STAND_PAGE_CURVE_MARGIN 10     // the graph inside its corners
#define STAND_PAGE_CURVE_TICKS 5       // the frame's ticks along each side
#define STAND_PAGE_CURVE_TICK_LENGTH 2 // each side of the frame

// The STAND (the pits), BDVITESSE (the gearing's speed graph) and CURVE (the
// engine's power curve, chunk_68b) pages' data (their ScenePage::m_data,
// Singleton<StandPage>::Get())
struct StandPage {
  // m_measureTexts' lines (ShowStats)
  enum {
    MEASURE_SPEED1_TIME,    // the time to the first speed
    MEASURE_SPEED2_TIME,    // and the second
    MEASURE_DIST1_TIME,     // the time over the first distance
    MEASURE_DIST2_TIME,     // and the second
    MEASURE_RANGE_TIME,     // the time over the range of speeds
    MEASURE_TOP_SPEED,      // the top speed
    MEASURE_TOP_SPEED_TIME, // and the time to it
    MEASURE_DIST1_SPEED,    // the speed at the first distance
    MEASURE_SPEED1,         // the first speed's label
    MEASURE_SPEED2,         // the second's
    MEASURE_RANGE           // the range's
  };

  Motor *m_motors; // by setup bank, bike and (gGameState.m_p1Bike) the series
  Motor *m_motor;  // the player's (set as STAND opens)
  MotorSetup m_setup; // the player's setup, as the page opened
  union {
    short m_bank;
    int m_bankWord; // the track's setup bank, read as a word by
                    // StandPage::ShowStats and the CURVE page
  };
  int m_recompute; // the speed graph to work out (set as BDVITESSE opens)
  // 0x1C: BDVITESSE's texts by stepper (UpdateGearing): the ratio's two
  // numbers (the parts' table's fraction) and, per gear, its top speed; the
  // sixth gear's ([5]) emptied with five gears (StandPage::BdVitesseOpen)
  CobjetText *m_ratioNum[8];
  CobjetText *m_ratioDen[8];    // 0x3C
  WidgetStepper *m_steppers[8]; // 0x5C: the setup's steppers
  CobjetText *m_topSpeed[6];    // 0x7C
  CobjetText *m_bestSpeed;      // the speed graph's best (UpdateGearing)
  Widget *m_gear6Stepper;       // its state 0 with five gears (WidgetWord)
  Cobjet *m_graphCorner0; // the speed graph's corners' objects (its screen
  Cobjet *m_graphCorner1; // box, StandPage::BdVitesseDraw)
  Cobjet *m_gear6Object;  // shown (Cobjet::FLAG_SHOWN) with six gears
  int m_curveMaxX; // 0xA8: the CURVE graph's bounds (engine speed, power)
  int m_curveMaxY;
  int m_curveMinX;
  int m_curveMinY;
  int m_speeds[0x21]; // the speeds sampled
  // 0x13C: nothing of this page's (the SR pages' code reading these offsets
  // has a WorldPage)
  u8 m_pad13C[0x1EBC];
  MotorStats m_stats[2 * STAND_PAGE_BANK_COUNT]; // by setup bank and units
  WidgetStepper *m_engine;   // 0x2160: the CURVE page's engine choice (from 1)
  Cobjet *m_curveCorners[2]; // the graph's corners
  CobjetText *m_curvePower;  // 0x216C: the peak's power, in hp
  CobjetText *m_curveRpm;    // and engine speed
  CobjetText *m_curveRedline;
  int m_graphTop;                                       // the graph's top value
  int m_graphBottom;                                    // its bottom value
  CobjetText *m_measureTexts[STAND_PAGE_MEASURE_COUNT]; // the measures' lines
  int m_unitTexts[2];  // the units' names, kph and mph
  int m_topSpeedLabel; // the measures' labels' text ids: the top speed's time
  u8 m_pad21B8[4];     // nothing reads them
  int m_dist1Label;    // and the speed at the first distance
                       // (StandPage::ShowStats)
  // The pits' question's two answers and two objects, shown (flag 2) while it
  // is asked (StandPage::ShowPits)
  Widget *m_pitsWidgets[2];
  Cobjet *m_pitsObjects[2];
  int m_listCount; // group 1's list's count, kept while the pits show
  // The pits' questions (StandPage::ShowPits): asked (StandPage::ActionClear),
  // answered (StandPage::ActionPitsYes, StandPage::ActionPitsNo: the setup put
  // back), and shown
  int m_clearAsked;
  int m_pitsYes;
  int m_pitsNo;
  int m_pitsShown;

  // Measure k's line: a time in hundredths as seconds and hundredths, or none
  void ShowTime(int line, int time);
  // BDVITESSE's texts and graph from the setup's gearing (each frame)
  void UpdateGearing(Scene *scene);

  // The measures shown (the stats), and the pits' question shown or hidden
  static void ShowStats(Scene *scene);
  static void ShowPits(ScenePage *page, int shown);

  // The STAND page's hooks and actions
  static void Open(Scene *scene, int);
  static void Close(Scene *scene, int forward);
  static void Handle(Scene *scene);
  static void ActionClear(Scene *scene, int why, Widget *);
  static void ActionPitsYes(Scene *scene, int why, Widget *);
  static void ActionPitsNo(Scene *scene, int why, Widget *);
  // The BDVITESSE page's, and its PIGNON action (a sprocket's stepper)
  static void BdVitesseOpen(Scene *scene, int);
  static void BdVitesseClose(Scene *scene, int forward);
  static void BdVitesseHandle(Scene *scene);
  static void BdVitesseDraw(Scene *scene);
  static void ActionPignon(Scene *scene, int why, Widget *widget);
  // The CURVE page's (main.cpp), and its graph's ease: from fromValue at
  // position == from to toValue at position == to
  static void CurveOpen(Scene *scene, int);
  static void CurveClose(Scene *scene, int goingOn);
  static void CurveDraw(Scene *scene);
  static int CurveEase(int position, int from, int to, int fromValue,
                       int toValue);

private:
  friend struct CModuleMenu;
  friend struct Singleton<StandPage>;
  // The menu's (made by the SDF file's load, bound by CModuleMenu::Start)
  static StandPage *s_instance;
};

#define CONFIG_PAGE_PLAYERS 2
#define CONFIG_PAGE_BUTTON_SLOTS 10   // m_buttons' per player
#define CONFIG_PAGE_DIGITAL_IMAGES 14 // a layout's m_digital entries read
#define CONFIG_PAGE_ANALOG_IMAGES 20  // and its m_analog's
// a layout's m_analog entries that give the stick slots two images (2),
// and the images they give
#define CONFIG_PAGE_ANALOG_STICK 17
#define CONFIG_PAGE_ANALOG_STICK2 19
#define CONFIG_PAGE_STICK_FLAG 2
#define CONFIG_PAGE_IMAGE_STICK 20  // and CONFIG_PAGE_IMAGE_STICK + 1
#define CONFIG_PAGE_IMAGE_STICK2 22 // and CONFIG_PAGE_IMAGE_STICK2 + 1
#define CONFIG_PAGE_SLOT_STICK 2    // the slots they go in: this and the next
// the layout steppers' last choice, by pad
#define CONFIG_PAGE_LAST_DIGITAL_LAYOUT 7
#define CONFIG_PAGE_LAST_ANALOG_LAYOUT 6
#define CONFIG_PAGE_VIBRATION_FRAMES 5 // a VIB action's

// The CONFIGURATION page's data (its ScenePage::m_data,
// Singleton<ConfigPage>::Get()): the pad buttons' images
// (ConfigPage::SetImages), the objects showing each player's buttons, pad and
// vibration, and its pad's type
struct ConfigPage {
  // The pads' types (m_padTypes: the input's, the high nibble of the pad's
  // data)
  enum { PAD_DIGITAL = 4, PAD_ANALOG = 7 };

  int m_images[24];           // the buttons' textures (Vrm::s_table's)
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

  // Its images from Vrm::s_table (CModuleMenu::Start)
  void SetImages();
  // Each frame: the players' pads, buttons and vibrations shown
  void Show(Scene *scene);

  // The page's hooks, action (VIB) and pad-type key
  static void Start(Scene *scene, int);
  static void Close(Scene *scene, int goingOn);
  static void Handle(Scene *scene);
  static void ActionVib(Scene *scene, int unused, Widget *widget);
  static void PadTypeKey(Ev *event, CModule *module, ScenePlayer *player);

private:
  friend struct CModuleMenu;
  friend struct Singleton<ConfigPage>;
  // The menu's (made by the SDF file's load, bound by CModuleMenu::Start)
  static ConfigPage *s_instance;
};

// The WORLD pages' data (and the SR pages', the DRAGSTER, TRIAL and TRAFFIC
// pages'; Singleton<WorldPage>::Get(), 0x144 bytes, made by
// CModuleMenu::Start): pictures drawn in pairs of frames, from four tables of
// 18 VRM textures, a work buffer and two VRAM places
#define WORLD_PICTURE_COUNT 18 // WorldPage's tables'
#define WORLD_WORK_SIZE 0x2400 // WorldPage::m_work's
struct WorldPage {
  BsPicture *m_pics[WORLD_PICTURE_COUNT];     // 0x00
  BsPicture *m_pics2[WORLD_PICTURE_COUNT];    // 0x48
  PictureMask *m_masks[WORLD_PICTURE_COUNT];  // 0x90: m_pics' masks
  PictureMask *m_masks2[WORLD_PICTURE_COUNT]; // 0xD8: m_pics2's
  WorkBuf m_work;                             // 0x120: WORLD_WORK_SIZE bytes
  int m_x, m_y;   // 0x12C: where in VRAM (Vrm::s_table's 0x82)
  int m_x2, m_y2; // 0x134: and the second place (0x83)
  int m_shown;    // 0x13C: the frame drawn (-1: none)
  int m_next;     // 0x140: the frame to draw

  // The WORLD pages' hooks, the SR (the race's set-up: SRCHAMP, SRSINGLE)
  // pages' and the DRAGSTER, TRIAL and TRAFFIC pages' openings
  static void Open(Scene *scene, int);
  static void Disp(Scene *scene);
  static void EndDraw(Scene *scene);
  static void SrDisp(Scene *scene);
  static void SrChampPreOpen(Scene *scene, int);
  static void SrSinglePreOpen(Scene *scene, int);
  static void DragsterOpen(Scene *scene, int);
  static void TrialOpen(Scene *scene, int);
  static void TrafficOpen(Scene *scene, int);

private:
  friend struct CModuleMenu;
  friend struct Singleton<WorldPage>;
  // The menu's (CModuleMenu::Start's, freed by CModuleMenu::Destroy)
  static WorldPage *s_instance;
};
// The track pages' data (chunk_70b's): made and freed by CModuleMenu::Start and
// CModuleMenu::Destroy
extern char gMenuIntFormat[]; // "%d"

// A message of the card pages: its text id
struct CardText {
  u16 m_text;
  u16 m_pad02; // nothing reads it
};

// The MOTOS pages' data (their ScenePage::m_data): the title's three texts
// (MotosPage::Open picks one by the players and m_goMotos2Mode), the lists by
// track of the bikes' class and kind, the setups' digits by kind and class
// (four rows of 32 bytes, a digit by bike), the bikes' list, the bike's
// picture, its eight names and values (texts by bike), and the four digits'
// texts
struct MotosPicture;
struct MotosPage {
  // The title's text models (MotosPage::Open): with two players, [0] when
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

  static void Open(Scene *scene, int);
  static void Close(Scene *scene, int forward);
  static void Handle(Scene *scene);
  static void Draw(Scene *);
  // The selected bike's four digits shown; returns its index (-1: not a MOTOS
  // page)
  static int Update(Scene *scene, ScenePage *page);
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

// The card task's limits and sizes
#define CARD_TASK_MAX_RETRIES 6     // the requests sent again before failing
#define CARD_TASK_FILE_SIZE 0x1FF0  // the card file's bytes (m_buffer, m_size)
#define CARD_TASK_HEADER_SIZE 0x400 // its header (title and icons), then data
#define CARD_TASK_GAUGE_WIDTH 0x1AE // the progress gauge's, in pixels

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

  int m_state;    // its step (STATE_*)
  int m_retries;  // 0x04: the request sent again, up to CARD_TASK_MAX_RETRIES
                  // times
  int m_result;   // 0x08: Card::Update's last
  int m_progress; // 0x0C: Card::Update's out, in thousandths (the gauge)
  int m_timer;    // 0x10: frames, for the messages shown
  short m_done;   // 0x14: the save or load done
  short m_failed; // 0x16
  CobjetText *m_message; // 0x18: its text id the message's
  u8 m_pad1C[8];         // nothing reads them
  Cobjet *m_box;         // 0x24: the message's box, shown with FLAG_SHOWN
  Widget *m_buttons[2];  // 0x28: the two answers (m_answer 1 and 2)
  int *m_widgetState; // a widget's first word: its state (bits 16-19) cleared
                      // (CardTask::ClearWidget)
  u8 *m_buffer;  // 0x34: the save's data at CARD_TASK_HEADER_SIZE (a GameState)
  int m_size;    // 0x38
  char *m_name;  // 0x3C: the file's
  char *m_title; // 0x40: the save's title (Card::RequestSave's)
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
  void StartupText(int text);
  int StartupUpdate();
  void LoadUpdate();
  void ClearWidget();
  void ShowButtons();
  void HideButtons();
  void HideBox();
  void ShowBox();
  void Message(int message);
  void DrawGaugeAt(int x, int y, int fill);

  // The LOAD, SAVE and LECTURE (the start-up load) pages' hooks: the task
  // started, stepped and drawn each frame, and its result taken
  static void LoadOpen(Scene *scene, int);
  static void LoadClose(Scene *scene, int);
  static void LoadHandle(Scene *scene);
  static void LoadDraw(Scene *scene);
  static void SaveOpen(Scene *scene, int);
  static void SaveClose(Scene *scene, int);
  static void SaveHandle(Scene *scene);
  static void SaveDraw(Scene *scene);
  static void LectureOpen(Scene *scene, int);
  static void LectureClose(Scene *scene, int);
  static void LectureHandle(Scene *scene);
};

// The pages the menus' scripts name (gMenuData), their types unknown
extern void *gMotosPage, *gMotos2Page, *gLoadPage, *gSavePage;
// The main menus' named data (gMenuBindings' m_data): CModuleMenu::Start sets
// their values
extern SceneNamed gMenuData[];
extern SceneBindings
    *gMenuBindings; // the main menus' (made by CModuleMenu::BindingsInit)
extern SceneBindings
    *gOptionBindings; // the in-game options' (CModuleGameMenu::BindingsInit)

// The menus' hooks (SceneHook), actions (SceneAction) and callbacks
// (SceneCallback) are their pages' static methods, taken by address in
// menupages.cpp's tables: a hook's int and an action's Widget unused where
// unnamed. The pages below have no data of their own (their ScenePage::m_data
// is none, or not read).

// 1ERPAGE: the first page (the publisher's picture), shown 20 seconds
struct FirstPage {
  static void Open(Scene *scene, int);
  static void Disp(Scene *scene);
  static void Close(Scene *scene, int);
};

// START: the title page (the second player's button by the pads plugged in,
// the cheats' key and the build's text)
struct StartPage {
  static void Start(Scene *scene, int);
  static void Handle(Scene *scene);
  static void Draw(Scene *);
  static void CheatKey(Ev *ev, CModule *module, ScenePlayer *player);
};

// NEWCHAMP: a new championship asked for (CLEARCHAMP: the progress cleared)
struct NewChampPage {
  static void ActionClear(Scene *scene, int why, Widget *);
};

// TIMEATTACK: the light set while it shows
struct TimeAttackPage {
  static void Open(Scene *scene, int);
  static void Close(Scene *scene, int);
};

// The end menus' (EndM_N.Sdf) SC.* pages, a bonus won: their music
struct BonusPage {
  static void Open(Scene *, int);
};

// GameSettings::m_screenX's and m_screenY's range (m_screenY from 0)
#define SCREEN_POS_X_MIN (-10)
#define SCREEN_POS_X_MAX 20
#define SCREEN_POS_Y_MAX 40

// SCREENPOS: the screen's position moved with the pad's arrows
struct ScreenPosPage {
  static void Start(Scene *scene, int);
  static void Close(Scene *scene, int forward);
  static void KeyLeft(Ev *ev, CModule *module, ScenePlayer *player);
  static void KeyRight(Ev *ev, CModule *module, ScenePlayer *player);
  static void KeyUp(Ev *ev, CModule *module, ScenePlayer *player);
  static void KeyDown(Ev *ev, CModule *module, ScenePlayer *player);
};

// The menu's music played as a volume's preview (SndPreview::s_handle*):
// started at the options' volume while a volume's stepper is pressed, or
// stopped
struct SndPreview {
  // Each frame: started, at the volume set, or stopped
  static void Update(void);
  static void Stop(void);

  static int s_handle;   // the music's sound, or -1 (stopped)
  static int s_stopTime; // when it stopped (gTimer's): started 100 after
  static s8 s_on;        // a volume's stepper pressed this frame
  static s8 s_master;    // the master volume's (played at full volume)
  static short s_volume; // the volume stepped, 0 to 100
};

// SOUND: the volumes' steppers (SNDCB, SNDMASTERCB: the preview's volume)
struct SoundPage {
  static void Handle(Scene *scene);
  static void Close(Scene *scene, int forward);
  static void ActionVolume(Scene *scene, int why, Widget *widget);
  static void ActionMasterVolume(Scene *scene, int why, Widget *widget);
};

// OPTIONS, the in-game menu's (gOptionBindings): its sound settings
struct OptionPage {
  static void Handle(Scene *scene);
  static void Close(Scene *scene, int forward);
};

#endif

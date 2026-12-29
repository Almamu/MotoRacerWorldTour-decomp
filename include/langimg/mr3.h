#ifndef LANGIMG_MR3_H
#define LANGIMG_MR3_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/mesh.h"
#include "langimg/module.h"
#include "langimg/race.h"
#include "langimg/rumble.h"
#include "langimg/world.h"

// CModuleMr3, the race's module (kind 0x10, 0xD0C bytes), on CModuleKeep
// (module.h). chunk_27 has its constructor (it names the object
// "CModuleMr3"), its destructor and its first methods; the race chunks have
// the rest of its vtable (chunks 27-38), and chunks 04-05 sort the race's
// entries through it.

extern "C" {
// A player's last gap at a gate (12 bytes, chunk_35's; its first two bytes are
// set to -1)
struct Mr3Pair {
  s8 m_behind; // the racer behind
  s8 m_ahead;  // the racer ahead
  s8 m_02;     // their places
  s8 m_03;
  u32 m_04; // their times at the gate
  u32 m_08;
};

// A HUD sprite (0x4C bytes, chunk_44's HudSpriteInit makes it): hud.h's
// HudSprite, with its fields as chunk_36 reads them. Its own type here, as
// mr3.h can't include hud.h (chunks 14, 27, 32, 36c, 37 and 39 declare hud.h's
// functions their own way)
struct Mr3Part {
  u8 m_00[4];
  int m_showTime; // how long it's shown
  u8 m_08[4];
  VtEntry *m_0C; // its vtable (gHudSpriteVtable)
  int m_place;   // its place
  int m_14;
  u8 m_18[0x20];
  int m_colour; // its colour
  int m_align;  // its alignment
  u8 m_40[8];
  int m_image; // its image
};

// A box on the screen with a model drawn in it and two lines of text under it
// (0x5C bytes), one per entry at the module's m_3B8: chunk_37 sets them up,
// chunk_58 moves them (Mr3PicMoveTo, Mr3PicUpdate) and draws them (Mr3PicDraw),
// chunk_32 draws those shown
struct Mr3Pic {
  Model *m_model;   // its model
  short m_04, m_06; // the model's centre
  short m_08, m_0A; // its size
  SVECTOR m_0C; // where it goes: x, y, then its size there (drawn while both
                // are > 0)
  SVECTOR m_14; // the lines' places: the first's x and y, then the second's
  SVECTOR m_1C; // m_14 moves from here
  SVECTOR m_24; // to here
  int m_2C;     // added to the second line's x
  char *m_30, *m_34; // the lines
  void *m_38, *m_3C; // their fonts
  SVECTOR m_40;      // m_0C moves from here
  SVECTOR m_48;      // to here
  int m_moveStart;   // when it started moving (gTimerRunTime)
  int m_moveTime;    // how long it takes
  short m_progress;  // how far along, in 4096ths
  short m_owner;     // whose it is (the module's m_C4, chunks 32 and 37)
};
// A player's flags (the module's m_488): chunk_30's camera is live while b0 is
// set, and chunk_32 reads b0-b9
struct Mr3Flags {
  u32 b0 : 1;
  u32 b1 : 1;
  u32 b2 : 1;
  u32 b3 : 1;
  u32 b4 : 1;
  u32 b5 : 1;
  u32 b6 : 1;
  u32 b7 : 1;
  u32 b8 : 1;
  u32 b9 : 1;
  u32 rest : 22;
};

// The race's steps (at the module's m_498): a word of flags, the step it's at,
// and the sequences (seq.h) the steps start (chunks 32-39)
struct Seq;
struct Mr3Step {
  unsigned m_lo : 21;
  unsigned m_15 : 2; // bits 21-22
  unsigned m_17 : 2;
  unsigned m_19 : 2;
  int m_idx : 5; // the step, -1 for none (bits 27-31)
  Seq *m_seqs[11];
};

// The track's map (the module's m_484, an SDF object): where it's drawn (a 0x68
// x 0x40 quad), how the track is turned onto it, and its two textures
// (gVrmTable[33] and [34])
struct VrmTexture;
struct TrackMap {
  short m_x, m_y;
  MATRIX m_mat;        // 0x04: the track to the map
  VrmTexture *m_dot;   // 0x24: the racers' dot
  VrmTexture *m_image; // 0x28: the map
};
void TrackMapInit(TrackMap *m, int x, int y);
void TrackMapDraw(TrackMap *m); // the map, and a dot for each racer in the race

// The race's script (the module's m_494, one of the race file's roots;
// chunk_32): the steps the race's end goes through, each of a kind and a length
// (ms, -1 for none) counted down in m_left: 0 a wait, 1 the places hidden, 2
// and 4 the player's bike given to the AI (m_entry and m_bike keep it; 3 and 4
// give it back), 5 the winning camera, 7 and 9 sequences, 8 a wait for the end,
// 10 the HUD's messages gone. Chunks 34-35 set the steps (Mr3ScriptSet), 33 and
// 36b step them
// A bike's AI tuning (0x34 bytes, CModuleMr3::m_390, by bike): what
// MotoAiSetup (chunk_42) scales by the track into the AI's speeds and grips
// (MotoAi's m_45C to m_48C)
struct MotoAiTuning {
  int m_00, m_04, m_08, m_0C, m_10, m_14, m_18, m_1C, m_20, m_24, m_28, m_2C,
      m_30;
};
// The track's bump maps (CModuleMr3::m_bumps): a height map of 64 by 64 bytes
// by slot, and each surface's slot (chunks 38 and 42 read the one under a
// bike)
struct TrackBumps {
  u8 *m_maps[8];
  u8 m_bySurface[8];
};

struct CobjetMotoHumain;
struct CModuleMr3;
struct Mr3ScriptStep {
  int m_kind; // 0 to 10
  int m_left;
  int m_length;
  RaceEntry *m_entry;
  CobjetMotoHumain *m_bike;
};
struct Mr3Script {
  Mr3ScriptStep *m_steps;
  int m_cur; // the current step, -1 for none
  int m_count;
};
void Mr3ScriptStop(Mr3Script *s,
                   CModuleMr3 *o); // the current step ended, none current
void Mr3ScriptSet(Mr3Script *s, int i, int kind, int length, RaceEntry *b,
                  CobjetMotoHumain *c);
// The first step from i that starts: 0 when there's none
int Mr3ScriptStart(Mr3Script *s, CModuleMr3 *o, int i);
int Mr3ScriptEndStep(Mr3Script *s, CModuleMr3 *o);
int Mr3ScriptUpdate(
    Mr3Script *s,
    CModuleMr3 *o); // the current step's frame: 0 once all are done
Mr3ScriptStep *Mr3ScriptCurrent(Mr3Script *s);

// What the module's entries 3 and 25 are given (Mr3Start, Mr3SetupRace): the
// race's mode, laps and kind
struct Mr3RaceArgs {
  int m_00;
  int m_mode; // the race's m_00
  int m_laps;
  int m_kind; // the race's m_08 (RaceTrackKind's)
};

// The level's demo header (its root 46, the module's m_demo; 0x134 bytes): the
// settings and results of the race its demo replay was recorded in, put back
// by RaceSettingsRestore (chunk_29) and Mr3ReplayRestore (chunk_38)
struct DemoLapTimes {
  u32 m_times[5][8]; // the race's m_F4
};
struct DemoInts5 {
  int m_00[5];
};
struct DemoHeader {
  u8 m_00[4];
  u8 m_04[0x28];           // the game state's from D_800D5F50 (chunk_29)
  DemoInts5 m_2C;          // D_800D5F70's
  DemoLapTimes m_lapTimes; // 0x40
  int m_track;             // 0xE0: gGameTrack's
  int m_mode;              // gGameMode's
  int m_raceMode;          // 0xE8: Mr3RaceArgs::m_mode's
  int m_twoPlayers;        // gGameTwoPlayers'
  int m_frames;            // 0xF0: the controls' recorder's frames recorded
  int m_size;              // 0xF4: the replay buffer's size (0: no demo)
  Record m_bestLap;        // 0xF8: the race's m_1DF8
  int m_104;               // the race's m_1E04
  DemoInts5 m_108;         // the race's m_194
  int m_bike;              // 0x11C: gGameBike's
  int m_120;               // D_800D5F30's
  int m_124;               // D_800D5F4C's
  u8 m_128[4];
  int m_12C; // D_800D5F44's
  int m_130; // D_800C8DBC's
};

// The level's restart points (its root 50, the module's m_restarts; the trial
// levels'): a path per AI entry
struct Mr3Restarts {
  int m_count;
  RacePath *m_paths;
};

// Put at `at`, moved to `to` in `ms`, moved along, drawn (chunk_58)
void Mr3PicSetPlace(Mr3Pic *p, SVECTOR *at);
void Mr3PicMoveTo(Mr3Pic *p, SVECTOR *to, int ms);
void Mr3PicUpdate(Mr3Pic *p);
void Mr3PicDraw(Mr3Pic *p);

struct CModuleMr3 : CModuleKeep {
  int *m_84;
  u8 m_88[0x14];
  Rumble m_rumble;         // 0x9C: the pads' vibration (rumble.h)
  Mr3Restarts *m_restarts; // 0xAC: the level's root 50
  int m_B0;
  int m_B4;
  CModuleGameMenu *m_gameMenu; // the game menu's (its m_mr3 is this module)
  int m_BC[2];                 // the players' tiles
  int m_C4[2];                 // and the others'
  int m_CC[2];
  int m_D4[2];
  int m_DC[2];
  u8 m_E4[0xC];
  u8 m_F0[0x200];
  void *m_2F0;
  int m_2F4;
  int m_startCount;   // how many times the race was started (chunk_36c)
  DemoHeader *m_demo; // 0x2FC: the level's root 46
  int m_300; // the frame ran unpaused: its controls recorded and checked
             // (chunk_33)
  int m_304;
  struct ReplayInput *m_replayInput; // its recorder of the controls (replay.h)
  int m_30C;
  struct HudFeed *m_310[2]; // the players' HUD feeds (hud.h)
  int m_318; // chunk_33's copies of the race's flags, kind and laps
  int m_31C;
  int m_320;
  int m_racing;        // the entries racing
  int m_playersRacing; // the players' (kind 1) racing
  int m_screens; // the screens: 2 with two players (the race's flags & 0xA8)
  u8 m_330[0x14];
  int m_344;
  int m_348;
  int m_34C;
  u8 m_350[4];
  int m_354;
  int m_358;
  int m_35C;
  Mr3Pair m_360[2]; // each player's last gap
  Race *m_race;     // 0x378
  short *m_37C;
  short m_380;
  short m_382;
  int m_384;
  struct Motor *m_motors; // the motors (motor.h), by slot
  int m_38C;
  MotoAiTuning *m_390; // by bike
  int m_394, m_398;
  int m_39C[2]; // by player: chunk_33's gauge's flash, from 0x1000 down
  int m_3A4[2]; // its last value
  int m_3AC;
  int m_3B0, m_3B4;
  Mr3Pic *m_3B8; // an array, by entry
  SVECTOR m_3BC, m_3C4, m_3CC, m_3D4;
  short m_3DC, m_3DE; // the two fonts' indices (chunk_37)
  int m_3E0;
  void *m_3E4;               // chunk_38's models by detail (Lod40)
  struct Cockpit *m_cockpit; // 0x3E8: the player's (cockpit.h; given to its
                             // entry, chunk_31)
  Track *m_track;            // the track (TrackReset)
  int m_3F0, m_3F4;
  int m_3F8[2];
  int m_400[2];
  int m_408[2];
  int m_410[2];
  int m_418[2];
  int m_420[2];
  int m_428[2];
  int m_430[2];
  s8 m_438[2]; // by player (chunk_30 counts it down)
  u8 m_43A[2];
  Camera *m_43C[2]; // the players' cameras (chunk_30)
  Camera *m_444[3]; // placed at a matrix and a position (chunk_37b's Mr3Start)
  int m_450;
  int m_454;
  int m_trackCams;  // the track's cameras (trackcam.h's TrackCamSet)
  void *m_trackCam; // the track camera in use (trackcam.h's TrackCam,
                    // chunk_30's Path30)
  int *m_460;       // chunk_34 reads its first
  void *m_464;      // an array, by player (chunk_30 reads ints)
  int m_468[2]; // by player: chunk_35 keeps the first player's place, chunk_29
                // clears them
  s8 m_470[2];  // the players' entries (chunk_17)
  u8 m_472[2];
  int m_474[2];
  int m_47C;
  int m_480;
  TrackMap *m_map;   // the track's map
  Mr3Flags m_488[2]; // the players' flags
  int m_490;
  Mr3Script *m_script; // 0x494
  Mr3Step *m_498;
  Frustum m_49C[2];
  Frustum m_7A4[3];
  ModelMesh m_C30; // chunk_56's ModelMeshInit, ModelMeshDelete
  int m_C5C;
  void *m_C60;
  TrackBumps *m_bumps; // the track's bumps (chunk_38)
  int m_C68;
  void *m_C6C;    // chunk_04's grids
  World *m_world; // the level's ground (SDF root 6)
  Mr3Part m_C74[2];
};

// The race's module while one of its vtable's entries 3, 4 and 5 runs
// (chunk_38's Mr3Start, chunk_32's Mr3Draw, its draw, and chunk_33's
// Mr3Frame, its frame): each sets it to gModuleAdding first and clears it
// at the end
extern CModuleMr3 *gRace;

// Its vtable's entries in its own file (chunk_27a): 18 and 19 its display
// turned on and off, 20 attached, 21 detached (the display's hook, the rumble
// and the HUD feeds stopped), 6 stopped (the race's sounds, the frustum, the
// replay paths and the level's visible lists freed, then entry 26), 7 destroyed
// (the cameras deleted) and 26 its bikes freed. 6 and 7 first put back the five
// globals CModuleKeep keeps. Its file's static initializer constructs the two
// replay paths and gWorldViews (the users counted), the finalizer destructs
// them
int CModuleMr3DisplayOn(CModuleMr3 *o);
int CModuleMr3DisplayOff(CModuleMr3 *o);
int CModuleMr3Attach(CModuleMr3 *o, int f);
void CModuleMr3Detach(CModuleMr3 *o);
void CModuleMr3Stop(CModuleMr3 *o);
void CModuleMr3Destroy(CModuleMr3 *o);
void CModuleMr3FreeBikes(CModuleMr3 *o);
// The level's VRM file's name (Data\Final\<name><suffix>.Vrm): its name by
// number, in gTextBuf
char *Mr3VrmFileName(int i);
// The same declared with the two more arguments chunk_29's call passes it
// (unread)
char *Mr3VrmFileName3(int i, int x, int f) asm("Mr3VrmFileName");
void CModuleMr3StaticFini(void);
void CModuleMr3StaticInit(void);
// The players' cameras (chunk_30). Player i follows entry k (Mr3SetPlayerEntry,
// -1 for none); its camera's view kind (0 to 5: 1 the cockpit, 0 on the bike, 2
// and up the chase views' distances D_800CB2F8 and heights D_800CB2F4) set,
// stepped back or reset, and its pitch, yaw and point (m_400 to m_410) and
// distance (m_3F8) kept by player. Each frame (Mr3CamerasUpdate,
// Mr3CameraUpdate) the camera's mode (m_430) is chosen: from the bike
// (Mr3CameraModeFromBike: 9 when it can go on, 7 the cockpit, 8 on the bike, 1
// following, 0 a body), 3 an object's, 5 the track's cameras; then its mode's
// update runs (Mr3CameraFollow is mode 1's, the rest are named by their mode,
// or for what they do: 2 a chase camera kept at its distance, 6 along the track
// camera's path, 4 about a point)
int Mr3SetPlayerEntry(CModuleMr3 *o, int i, int k);
void Mr3CamerasReset(CModuleMr3 *o);
void Mr3SetCameraAngles(CModuleMr3 *o, int i, int pitch, int yaw, int c);
void Mr3SetCameraDistance(CModuleMr3 *o, int i, int v);
void Mr3CameraPrevView(CModuleMr3 *o, int i);
void Mr3SetCameraView(CModuleMr3 *o, int i, int kind);
void Mr3CameraDefaults(CModuleMr3 *o, int i);
void Mr3CamerasUpdate(CModuleMr3 *o);
void Mr3CameraModeFromBike(CModuleMr3 *o, int i, RaceEntry *b);
int Mr3CameraChooseMode(CModuleMr3 *o,
                        int i); // 0 when player i's camera isn't shown
int Mr3CameraTrack(CModuleMr3 *o,
                   int i); // mode 5: 0 when no track camera sees the bike
void Mr3CameraObject(CModuleMr3 *o, int i);  // 3
void Mr3CameraAtPoint(CModuleMr3 *o, int i); // 4
void Mr3CameraBody(CModuleMr3 *o, int i);    // 0
void Mr3CameraMode9(CModuleMr3 *o, int i);
void Mr3CameraMode8(CModuleMr3 *o, int i);
void Mr3CameraFollow(CModuleMr3 *const o, int i); // 1
void Mr3CameraChase(CModuleMr3 *const o, int i);  // 2
void Mr3CameraPath(CModuleMr3 *o, int i);         // 6
void Mr3CameraUpdate(CModuleMr3 *o, int i);
// The players' views (chunk_30): a camera's look and view matrices set and a
// frustum turned to its matrix (o unread); each shown player's (m_488's bit 0)
// frustum (m_49C) from its screen's camera (chunk_33, each frame); a camera's
// view made the one in use (gViewMatrix; o unread, chunk_32 before each view's
// drawing)
void Mr3ViewFrustum(CModuleMr3 *o, Camera *c, Frustum *f);
void Mr3UpdateFrustums(CModuleMr3 *o);
void Mr3UseCamera(CModuleMr3 *o, Camera *c);
// The race launched (chunk_29): its settings from a save (chunk_37b's), from
// the menu or for a demo; its game mode by the track (keep: the track kept as
// the mode's own); its track, bike and laps chosen by the mode; its modules
// posted (the race's and the game menu's, gRaceSlots their owner). RaceStart
// chooses the track and posts them (RaceStartI: the same declared int, its
// result read: the global load after the call then takes the original's $v1,
// chunks 27 and 29). Back from a race, the two modules are deleted, then the
// menu made or the next race started
void RaceStart(void);
int RaceStartI(void) asm("RaceStart");
int RaceSettingsFromMenu(void);
void RaceStartFromMenu(void); // the settings from the menu, then RaceStart
int DemoStart(int k);
void GameModeForTrack(int k, int keep);
int RaceChooseTrack(void);
int RacePostModules(void);
int RaceQuitToMenu(CModuleMr3 *o, CModuleGameMenu *m);
int RaceNext(CModuleMr3 *o, CModuleGameMenu *m);
// The race's modules' slots owner's vtable entries (gRaceSlotsVtable,
// module.h's ModuleSlotsOwner): 1 the level loaded, 2 its memory and views set
// up, 3 the music and race sounds stopped, 4 the views and VRM freed. Its
// base's entries each return 1. The file's static initializer constructs
// gRaceSlots
int RaceSlotsLoad(ModuleSlotsOwner *o);
int RaceSlotsStart(ModuleSlotsOwner *o);
int RaceSlotsStop(ModuleSlotsOwner *o);
int RaceSlotsEnd(void);
int ModuleSlotsOwnerEntry1(void);
int ModuleSlotsOwnerEntry2(void);
int ModuleSlotsOwnerEntry3(void);
int ModuleSlotsOwnerEntry4(void);
void RaceSlotsStaticInit(void);
// The track's picture's file name (Data\Final\<name>.bs, in gTextBuf) and its
// records drawn (or, with a set, its picture shown)
char *TrackPictureFileName(int k);
void TrackRecordsDraw(int a);
// Empty (chunk_33); CModuleMr3Stop's first call
void Mr3QuitHook(CModuleMr3 *o);

// The race set up and started (chunks 37-38). Its vtable's entry 2 (Mr3Setup),
// entry 3 (Mr3Start, chunk_38, given the race's mode, laps and kind: the bikes
// made, placed and set up, the ghost's and the replay's recorders, then
// Mr3RaceInit) and entry 25 (Mr3SetupRace, chunk_37: the mode and laps, the
// cameras, the buffers). The places' boxes (m_3B8) show the first three riders'
// places as they finish. m_304 is set while a replay is played (m_308 its
// recorder of the controls); the ghost is gReplayPathPlayed (replay.h).
struct CobjetMotoHumain;
int Mr3Setup(CModuleMr3 *o);
int Mr3RaceInit(CModuleMr3 *o);
void Mr3ResetEntry(CModuleMr3 *o, RaceEntry *b, int n,
                   int k); // on grid place k
void Mr3PlaceOnGrid(CModuleMr3 *o, RaceEntry *b, int n, int k);
void Mr3KeepGhost(CModuleMr3 *o); // the race's path kept as the next ghost
// The race's results kept as named values (the game's "GameMode",
// "NbPlayers"...): only the value is stored
void Mr3SetVar(CModuleMr3 *o, const char *name, int *var, int value);
// The race over: the ranking kept, then the next module (the championship's
// next race or the menu: chunk_29's RaceNext, RaceQuitToMenu)
void Mr3EndRace(CModuleMr3 *o);
void Mr3ShowGhost(
    CModuleMr3 *o); // the ghost's entry in the race while there's one
int Mr3ShowFinish(CModuleMr3 *o, RaceEntry *e);
void Mr3PlacesLayout(CModuleMr3 *o);
void Mr3ShowPlace(CModuleMr3 *o, u32 i, int k); // box i on player k's screen
void Mr3HidePlace(CModuleMr3 *o, u32 i);
void Mr3HidePlaces(CModuleMr3 *o);
void Mr3ClearPlace(CModuleMr3 *o, int i);
char *Mr3Text(CModuleMr3 *o,
              int i); // its text i (gTexts, by the module's table at m_37C)
char *Mr3TrackName(CModuleMr3 *o, int track); // the track's name (its text)
void RaceLoadSounds(void);
void Mr3ResetBike(CModuleMr3 *o, int k);
int Mr3SetupBike(CModuleMr3 *o, CobjetMotoHumain *s, int kind,
                 int k); // by kind: 1 a player's
int Mr3PlaceBike(CModuleMr3 *o, int k);
int Mr3ReplayRecord(
    CModuleMr3 *o); // the player's controls recorded for the frame
int Mr3ReplayPlay(CModuleMr3 *o); // and played back: the frame's event, or -1
void Mr3ReplayCheck(
    CModuleMr3 *o); // the bike's position checked against the recording's
int RaceEntryHitWalls(CModuleMr3 *o, RaceEntry *b);
// The race's path of checkpoints (an entry's m_55C, chunk_32): each frame the
// entry passes its next point (RaceEntryPassCheckpoint), its best counted and
// the point's time given to the race (RaceEntryReachCheckpoint, the time left
// in m_1DF0); done at the last point. RaceEntryRespawn puts the bike back at
// its last point after its time on surface 6; RaceEntryPenalty adds 5 s once
// it's x off (x over 0xF00)
int RaceEntryCheckpoints(RaceEntry *b, CModuleMr3 *o);
int RaceEntryPathDone(RaceEntry *b);
void RaceEntryReachCheckpoint(RaceEntry *b, int n, CModuleMr3 *o);
int RaceEntryPassCheckpoint(RaceEntry *b, CModuleMr3 *o);
void RaceEntryRespawn(RaceEntry *b);
void RaceEntryPenalty(RaceEntry *b, int x);
// The race's draw (its vtable's entry 4, chunk_32): the bikes for each view,
// the cheat's bits, the text, the time left, each view's text (Mr3HudLayout,
// player i's HUD layout, is declared in racehud.h)
int Mr3Draw(CModuleMr3 *o);
void Mr3DrawCheatBits(void);
void Mr3DrawBikes(CModuleMr3 *o, struct Display *s);
void Mr3DrawText(CModuleMr3 *o);
void Mr3DrawTimeLeft(CModuleMr3 *o);
void Mr3DrawViewText(CModuleMr3 *o, int i);
// chunk_36c: the race's entries in order (those of kind 2, then 1, then -1s:
// D_800D5F70), an entry put on the track's section it's at, and the file's
// static initializer (its users count gMr3StaticUsers); chunk_37b's
// Mr3SetupRaceEnd, called at the end of Mr3SetupRace, is empty
void Mr3StoreEntryOrder(CModuleMr3 *o);
void RaceEntryFindSection(CModuleMr3 *o, RaceEntry *b);
void Mr3StaticInit(void);
void Mr3SetupRaceEnd(CModuleMr3 *o);
// The race's frame (its vtable's entry 5, chunk_33): Mr3FrameBegin (the timer,
// the replay's controls, the players' flags, the entries counted), the HUD, the
// race's kind's own step, the bikes, the cameras, Mr3FrameRecord (the controls
// recorded and checked). Mr3EndCrashes ends the crashes when the module's m_2F4
// asks
int Mr3Frame(CModuleMr3 *o);
int Mr3FrameBegin(CModuleMr3 *o);
void Mr3CountEntries(
    CModuleMr3 *o); // the entries racing, the players', the screens
int Mr3StartSeqs(CModuleMr3 *o); // the places' boxes laid out, the sequences of
                                 // mode 2 started
int Mr3FrameRecord(CModuleMr3 *o);
int Mr3EndCrashes(CModuleMr3 *o);
void Mr3Entry15(void); // its vtable's entry 15, empty
// A player's view (chunk_33): the scene drawn (Mr3DrawView: the ground scanned,
// the cells' and the objects' marked to draw), the shadows set up
// (Mr3InitShadows, at the start) and drawn, and the HUD's parts: the dashboard,
// the next checkpoint marked, the points, the slipstream's arrows, the crouch's
// gauge
void Mr3DrawView(CModuleMr3 *o, int i);
void Mr3ScanGround(CModuleMr3 *o);
void Mr3MarkCells(CModuleMr3 *o, WorldCell **z, int n);
void Mr3MarkObjects(CModuleMr3 *o);
void Mr3InitShadows(CModuleMr3 *o);
void Mr3DrawShadows(CModuleMr3 *o);
void Mr3ShowDashboard(CModuleMr3 *o, int i, void *s);
void Mr3MarkNextPoint(CModuleMr3 *o, int i);
void Mr3DrawPoints(CModuleMr3 *o, int i, RaceEntry *b);
void Mr3DrawSlipstream(CModuleMr3 *o, int i);
struct Display;
void Mr3DrawCrouch(CModuleMr3 *o, struct Display *g, int i, int a);
// A message on player i's feed for ms, with the image of its kind (0-4,
// D_800C6804): the feed's line, or -1
int Mr3Message(CModuleMr3 *o, char *s, int ms, u32 i, int kind, int colour,
               int d);
// An entry's mode's name: "UNUSED", "NOTSTARTED", "RUNNING", "ARRIVED",
// "ELIMINATED" (0-4)
char *RaceModeName(int mode);
// The race's states (the race's m_1E08, chunks 33-36c): 1 the intro's sequences
// (Mr3IntroUpdate, Mr3NextIntroSeq), 2 the countdown (Mr3StartCountdown), 3
// racing (4 in a replay: Mr3StartRacing, Mr3RaceStart), 5-8 the race's end by
// its kind. Mr3ClockUpdate runs the race's clock and its time limit; each
// entry's time (Mr3EntryAddTime), its gates (Mr3EntryPassGate: the split,
// Mr3EntryGateTime, and the gap to the racer ahead), its laps (Mr3EntryLapDone,
// Mr3LapRestart in a ghost race) and its finish (Mr3EntryFinished). Mr3RaceOver
// keeps the times, the records and the results
void Mr3StartCountdown(CModuleMr3 *o);
void Mr3StartRacing(CModuleMr3 *o);
void Mr3EntryFinished(CModuleMr3 *o, RaceEntry *b, int k);
void Mr3RaceOver(CModuleMr3 *o);
int Mr3NextIntroSeq(CModuleMr3 *o);
int Mr3IntroUpdate(CModuleMr3 *o); // nonzero once it's over
int Mr3ClockUpdate(CModuleMr3 *o);
int Mr3EntryAddTime(CModuleMr3 *o, int k);
int Mr3EntryPassGate(CModuleMr3 *o, int k, RaceEntry *b);
void Mr3EntryLapDone(CModuleMr3 *o, int k, RaceEntry *b);
void Mr3LapRestart(CModuleMr3 *o, int k, RaceEntry *b);
void Mr3EntryGateTime(CModuleMr3 *o, int k, RaceEntry *b, int gate, int gap);
int Mr3RaceStart(CModuleMr3 *o);
// The bikes' frame (chunk_35): the AI's, each bike's, their sounds and smoke,
// their collisions and slipstreams, the places; the sounds' listeners
int Mr3BikesFrame(CModuleMr3 *o);
int Mr3AiFrame(CModuleMr3 *o);
void Mr3BikeEffects(CModuleMr3 *o);
void Mr3Collide(CModuleMr3 *o);
void Mr3Slipstream(CModuleMr3 *o, RaceEntry *a, RaceEntry *b, int d);
int RaceDistanceSq(Vector3 *a, Vector3 *b); // in 64ths, each axis clamped
void Mr3UpdatePlaces(CModuleMr3 *o);
void Mr3SoundsUpdate(CModuleMr3 *o, int all);
void Mr3RestartSounds(CModuleMr3 *o);
// Each state's step (chunks 36-36c, from Mr3Frame): 2 the countdown (nothing to
// do), 3 and 4 racing (over once no player or AI races), 5-6 and 7-8 the race's
// end (Mr3EndUpdate: the results and the end's script; then the results' menu,
// Mr3EndMenu or, in a championship or a series, Mr3EndMenuRanked). Mr3RaceReset
// sets the race up again (from Mr3EndCrashes)
int Mr3CountdownUpdate(CModuleMr3 *o);
int Mr3RacingUpdate(CModuleMr3 *o);
int Mr3EndUpdate(CModuleMr3 *o);
int Mr3EndMenu(CModuleMr3 *o);
int Mr3EndMenuRanked(CModuleMr3 *o);
void Mr3RaceReset(CModuleMr3 *o);
int Mr3StartIdle(
    CModuleMr3 *o); // the players still at the start given their idle pose
// An entry along the track's sections (its section, point and lap; chunk_36),
// the wrong way's sign, and sign i (D_800C8A70) shown on player s's screen for
// ms
int Mr3EntryFollowTrack(CModuleMr3 *o, int k, RaceEntry *b);
void Mr3WrongWay(CModuleMr3 *o, int k, RaceEntry *b, TrackSection *s);
void Mr3ShowSign(CModuleMr3 *o, int i, int s, int ms);
// The module's cockpit given to the entry when it's the player's (chunk_31)
void RaceEntrySetCockpit(RaceEntry *b, CModuleMr3 *o);
// An entry's bike's model parts, or an object's, set from the race's m_0C
// (chunk_38)
struct Cobjet;
void Mr3SetBikeLods(CModuleMr3 *o, int i);
void Mr3SetObjectLods(CModuleMr3 *o, Cobjet *c);
}

#endif

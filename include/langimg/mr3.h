#ifndef LANGIMG_MR3_H
#define LANGIMG_MR3_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/faceanim.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/mesh.h"
#include "langimg/module.h"
#include "langimg/race.h"
#include "langimg/replay.h"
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
  s8 m_behind;      // the racer behind
  s8 m_ahead;       // the racer ahead
  s8 m_behindPlace; // their places
  s8 m_aheadPlace;
  u32 m_behindTime; // their times at the gate
  u32 m_aheadTime;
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
  int m_x;       // its place
  int m_y;
  u8 m_18[0x20];
  int m_colour; // its colour
  int m_align;  // its alignment
  u8 m_40[8];
  int m_image; // its image
};

// A box on the screen with a model drawn in it and two lines of text under it
// (0x5C bytes), one per entry at the module's m_pics: chunk_37 sets them up,
// chunk_58 moves them (Mr3PicMoveTo, Mr3PicUpdate) and draws them (Mr3PicDraw),
// chunk_32 draws those shown
struct Mr3Pic {
  Model *m_model;   // its model
  short m_cx, m_cy; // the model's centre
  short m_w, m_h;   // its size
  SVECTOR m_box;   // where it goes: x, y, then its size there (drawn while both
                   // are > 0)
  SVECTOR m_lines; // the lines' places: the first's x and y, then the second's
  SVECTOR m_linesFrom;     // m_lines moves from here
  SVECTOR m_linesTo;       // to here
  int m_line2Dx;           // added to the second line's x
  char *m_line1, *m_line2; // the lines
  void *m_font1, *m_font2; // their fonts
  SVECTOR m_boxFrom;       // m_box moves from here
  SVECTOR m_boxTo;         // to here
  int m_moveStart;         // when it started moving (gTimerRunTime)
  int m_moveTime;          // how long it takes
  short m_progress;        // how far along, in 4096ths
  short m_owner; // whose it is (the module's m_hudScreen, chunks 32 and 37)
};
// A player's flags (the module's m_playerFlags): chunk_30's camera is live
// while b0 is set, and chunk_32 reads b0-b9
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

// The race's steps (at the module's m_steps): a word of flags, the step it's
// at, and the sequences (seq.h) the steps start (chunks 32-39)
struct Seq;
struct Mr3Step {
  unsigned m_lo : 21;
  // bits 21-22: sequence 10 started, a second before the start (Mr3ClockUpdate)
  unsigned m_lastSecondSeq : 2;
  unsigned m_17 : 2; // set as the race's step starts, cleared with the clock's
                     // start and the end; never read
  unsigned m_clockOn : 2;
  int m_idx : 5; // the step, -1 for none (bits 27-31)
  Seq *m_seqs[11];
};

// The track's map (the module's m_484, an SDF object): where it's drawn (a 0x68
// x 0x40 quad), how the track is turned onto it, and its two textures
// (gVrmTable[33] and [34])
struct VrmTexture;
struct Backdrop;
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
// MotoAi::Setup (motoai.cpp) scales by the track's skill into the AI's settings
// (MotoAi's fields of the same names; m_group and the start's not scaled)
struct MotoAiTuning {
  int m_maxSpeed, m_lineBase, m_lineScale, m_accel0, m_decel, m_launchScale,
      m_group, m_breakSecs, m_pressSecs, m_behindBoost, m_aheadBoost,
      m_startAccel, m_startDist;
};
// The track's bump maps (CModuleMr3::m_bumps): a height map of 64 by 64 bytes
// by slot, and each surface's slot (chunks 38 and 42 read the one under a
// bike)
struct TrackBumps {
  u8 *m_maps[8];
  u8 m_bySurface[8];
};

// An object (0x30 bytes) of an unknown class: its flags, a mesh and a buffer it
// owns. Its only instance is chunk_37b's file-scope static (D_800CB3D0), built
// and destroyed by that file's static constructor and destructor
// (Mr3SetupStaticInit, Mr3SetupStaticFini, under gMr3SetupStaticUsers); nothing
// else reads it, so what it is isn't known (#162)
struct Mr3Static {
  struct {
    unsigned m_a : 12;
    unsigned m_b : 2;
    unsigned m_c : 2;
    unsigned m_d : 16;
  } m_00;
  ModelMesh *m_04; // deleted with it
  int m_08;        // only written, never read
  u8 m_0C[0x1C];
  void *m_28; // only freed (and cleared): nothing allocates it by name
};

// chunk_58: its constructor and destructor (f & 1: deletes it too)
Mr3Static *func_8008784C(Mr3Static *s);
void func_8008788C(Mr3Static *s, int f);

// The level's bike models (CModuleMr3::m_lods, one of its SDF roots): what
// BikeDraw (chunk_38) draws by detail and selection, and the poses
// RaceEntryAnimate reads (from 4)
struct Mr3BikeModels {
  u8 m_00[0x290];
  struct AnimModel *m_models[1][2]; // by detail, then selection
  FaceAnim m_faces[2][2];           // 0x298: the faces' animations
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
  int m_00;   // no use as a field (only its place in the struct)
  int m_mode; // the race's m_00
  int m_laps;
  int m_kind; // the race's m_08 (RaceTrackKind's)
};

// The level's demo header (its root 46, the module's m_demo; 0x134 bytes): the
// settings and results of the race its demo replay was recorded in, put back
// by RaceSettingsRestore (chunk_29) and Mr3ReplayRestore (chunk_38)
struct DemoLapTimes {
  u32 m_times[5][8]; // the race's m_endLapTimes
};
struct DemoHeader {
  u8 m_00[4];
  ReplayDemoSeats m_seats;    // 0x04: gGameSeats'
  ReplayDemoWords m_2C;       // gGameEntryOrder's
  DemoLapTimes m_lapTimes;    // 0x40
  int m_track;                // 0xE0: gGameTrack's
  int m_mode;                 // gGameMode's
  int m_raceMode;             // 0xE8: Mr3RaceArgs::m_mode's
  int m_twoPlayers;           // gGameTwoPlayers'
  int m_frames;               // 0xF0: the controls' recorder's frames recorded
  int m_size;                 // 0xF4: the replay buffer's size (0: no demo)
  Record m_bestLap;           // 0xF8: the race's m_bestLap
  int m_endClock;             // the race's m_endClock
  ReplayDemoWords m_endTimes; // the race's m_endTimes
  int m_bike;                 // 0x11C: gGameBike's
  int m_difficulty;           // gGameDifficulty's
  int m_aiSkill;              // gGameAiSkill's
  u8 m_128[4];
  int m_laps;     // gGameLaps's
  int m_randSeed; // the race's random seed (gRaceSeed's)
};

// The level's export buffer's split (its root 47, gMr3BufferSizes; chunk_29
// defines the pointer): the skid marks' part and the controls' recorder's, in
// 8-byte units
struct Mr3BufferSizes {
  int m_00; // no use as a field (only its place in the struct)
  int m_skidMarks;
  int m_replay;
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
  int *m_drawCount; // how many objects to draw from m_objects (racedraw.cpp;
                    // the level's root 18)
  u8 m_88[0x14];
  Rumble m_rumble;         // 0x9C: the pads' vibration (rumble.h)
  Mr3Restarts *m_restarts; // 0xAC: the level's root 50
  int m_B0;                // the level's root 44, never read
  int m_replaySizes; // the level's root 45: two sizes, the controls' recorder's
                     // (ReplayInputAlloc's b and c, Mr3SetupRace)
  CModuleGameMenu *m_gameMenu; // the game menu's (its m_mr3 is this module)
  // The players' screens, by player (each a row of the display's screens,
  // CModuleMr3Attach): the 3D view (+7), the HUD's texts and sprites (+3), the
  // feed (+2); m_CC (+0) and m_DC (+6) aren't read for the race
  int m_viewScreen[2];
  int m_hudScreen[2];
  int m_panelScreen[2];
  int m_feedScreen[2];
  int m_DC[2];        // only written, never read
  u8 m_kindSeen[0xC]; // a flag per object kind, cleared each frame (chunk_03)
  u8 m_F0[0x200];     // cleared when made, never read
  struct BikeControls *m_controls; // the two players' controls
  int m_restart;    // the race to be reset (the game menu's restart, chunk_24):
                    // Mr3EndCrashes does it
  int m_startCount; // how many times the race was started (chunk_36c)
  DemoHeader *m_demo; // 0x2FC: the level's root 46
  int m_recordFrame;  // the frame ran unpaused: its controls recorded and
                      // checked (chunk_33)
  int m_replaying;    // a replay is played
  struct ReplayInput *m_replayInput; // its recorder of the controls (replay.h)
  int m_keptView; // the first player's view kept over a replay, or -1
  struct HudFeed *m_feeds[2]; // the players' HUD feeds (hud.h)
  int m_318; // chunk_33's copies of the race's flags, kind and laps (written,
             // never read)
  int m_31C;
  int m_320;           // only written, never read
  int m_racing;        // the entries racing
  int m_playersRacing; // the players' (kind 1) racing
  int m_screens; // the screens: 2 with two players (the race's flags & 0xA8)
  u8 m_330[0x14];
  int m_freeSlot; // the objects' list's free slot (chunk_37b, as it adds the
                  // bikes)
  int m_ended;    // set once the race is over (CModuleMr3Stop): no more frames
  int m_34C;      // chunk_03 tests it; only cleared
  u8 m_350[4];
  int m_354;    // set when made, never read
  int m_reset;  // the race was just reset (Mr3RaceReset), until the frame's end
  int m_paused; // gTimerPaused, for the frame
  Mr3Pair m_gaps[2];  // each player's last gap to the racer ahead or behind, at
                      // a gate (racestep.cpp)
  Race *m_race;       // 0x378
  short *m_textIds;   // the module's texts' ids in gTexts (Mr3Text)
  short m_bikesStep;  // the bikes are stepped this frame (Mr3BikesFrame)
  short m_bikesState; // 1 the bikes stepped with their sounds, 0 stopped (the
                      // race's end), < 0 counting up to 0
  int m_384;          // cleared when made, never read
  struct Motor *m_motors;    // the motors (motor.h), by slot
  int m_38C;                 // the level's root 33, never read
  MotoAiTuning *m_aiTunings; // the AI's tunings by bike (the level's root 31;
                             // MotoAi::Setup)
  int m_drawnCount;          // the bikes' drawn models counted (chunk_32)
  int m_startAngles;   // the entries' angles at the start (SVECTORs, chunk_36c)
  int m_gaugeFlash[2]; // by player: chunk_33's gauge's flash, from 0x1000 down
  int m_gaugeLast[2];  // its last value
  int m_crouchY;       // the crouch gauge's height on the screen
  int m_signX, m_signY; // where the signs (m_signs) are shown
  Mr3Pic *m_pics;       // the places' boxes, by entry
  // Where the boxes move from and to, and their lines (chunk_37b sets them by
  // the layout)
  SVECTOR m_picFrom, m_picTo, m_picLinesFrom, m_picLinesTo;
  short m_picFont1, m_picFont2; // the two fonts' indices (chunk_37)
  int m_animList;               // the race's animations (AnimList)
  Mr3BikeModels *m_lods;        // the bikes' models by detail (an SDF root)
  struct Cockpit *m_cockpit;    // 0x3E8: the player's (cockpit.h; given to its
                                // entry, chunk_31)
  Track *m_track;               // the track (TrackReset)
  int m_3F0;                    // cleared when made, never read
  int m_traffic;                // the traffic (traffic.h)
  // The players' cameras' settings, by player (chunk_30): the distance, the
  // pitch and yaw, a third angle (Mr3SetCameraAngles; never read), the point
  // looked at (x, y, z, in 4ths), the mode, and the frames its speed is not
  // taken (counted down)
  int m_camDistance[2];
  int m_camPitch[2];
  int m_camYaw[2];
  int m_410[2]; // only written, never read
  int m_camPointX[2];
  int m_camPointY[2];
  int m_camPointZ[2];
  int m_camMode[2];
  s8 m_camCut[2];
  u8 m_43A[2];
  Camera *m_cameras[2]; // the players' cameras (chunk_30)
  // The HUD screens' cameras (by player, then screen 2's), placed at a matrix
  // and a position (chunk_37b's Mr3Start)
  Camera *m_hudCameras[3];
  int m_focal; // the views' screens' focal length (the race's settings)
  int m_454;   // and their m_F4
  struct TrackCamSet *m_trackCams; // the track's cameras (trackcam.h)
  struct TrackCam *m_trackCam;     // the track camera in use (trackcam.h)
  // the level's root 35: raceclock.cpp reads its first word (-1: the steps'
  // sequences not started); what it holds isn't known
  int *m_460;
  struct Cobjet **m_chars; // the players' characters (chunk_38)
  int m_lastPlace[2];  // by player: chunk_35 keeps the first player's place,
                       // chunk_29 clears them
  s8 m_playerEntry[2]; // the players' entries (chunk_17)
  u8 m_472[2];
  int m_bodies[2]; // the bodies the players' cameras follow (chunk_30)
  int m_buffer;    // the skid marks' and the replay's memory (chunk_37b)
  int m_480;       // cleared when made, never read
  TrackMap *m_map; // the track's map
  Mr3Flags m_playerFlags[2]; // the players' flags
  int m_hudRedraw;     // the HUD's labels drawn anew, not their stored packets
                       // (HudLayoutDraw's stored)
  Mr3Script *m_script; // 0x494
  Mr3Step *m_steps;
  Frustum m_frustums[2];    // the players' views'
  Frustum m_hudFrustums[3]; // the HUD screens'
  ModelMesh m_mesh;         // chunk_56's ModelMeshInit, ModelMeshDelete
  int m_C5C;                // cleared when made, never read
  Backdrop *m_backdrop;     // the sky (backdrop.h, chunks 64-65)
  TrackBumps *m_bumps;      // the track's bumps (chunk_38)
  int m_viewScale;    // GteSetViewMatrix's scale (raceframe.cpp); always 1
  void *m_coll;       // the ground's collision surface (CollSurface)
  World *m_world;     // the level's ground (SDF root 6)
  Mr3Part m_signs[2]; // the signs shown, by player (Mr3ShowSign)
};

// The race's module while one of its vtable's entries 3, 4 and 5 runs
// (chunk_38's Mr3Start, chunk_32's Mr3Draw, its draw, and chunk_33's
// Mr3Frame, its frame): each sets it to gModuleAdding first and clears it
// at the end
extern CModuleMr3 *gRace;
// The race module's files' globals that more than one of them reads, each
// defined in one of them (its own declaration kept there, docs/data_map.md)
extern int D_800CB374, gMr3IntroDone,
    gMr3IntroSkipped; // gMr3IntroSkipped: a kind-4 replay's intro skipped (the
                      // panels end)
extern int gPicAspects; // the pictures' aspects (w / -h), declared small
extern int gSlipstreamFrame[2];
extern int gReplayCaptionEntry;
extern int *gCamViewHeights, *gCamViewDistances;      // racecamera.cpp's
extern int gRaceSlotsVtable, gModuleSlotsOwnerVtable; // raceslots.cpp's
extern int gSlipstreamImage0, gSlipstreamImage1, gSlipstreamImage2;
extern char gMr3FinalPositionName[], gMr3PointsRankingName[];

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
// and up the chase views' distances gCamViewDistances and heights
// gCamViewHeights) set, stepped back or reset, and its pitch and yaw
// (m_camPitch, m_camYaw; m_410 written, never read), its point (m_camPointX-Z)
// and distance (m_camDistance) kept by player. Each frame (Mr3CamerasUpdate,
// Mr3CameraUpdate) the camera's mode (m_camMode) is chosen: from the bike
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
// frustum (m_frustums) from its screen's camera (chunk_33, each frame); a
// camera's view made the one in use (gViewMatrix; o unread, chunk_32 before
// each view's drawing)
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
// The race's settings put back from a demo's header: 0 without one
int RaceSettingsRestore(DemoHeader *s);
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
// The first byte of chunk_70b's 12 (gWidescreen, a u8[12] there, defined under
// a second name): CModuleMr3Attach sets it when the settings' m_108 is clear
// (the views' lenses' ratio 0x30000 / 36, not 0xC000 / 12); chunks 03 and 65
// read it
extern s8 gWidescreen;

// The race set up and started (chunks 37-38). Its vtable's entry 2 (Mr3Setup),
// entry 3 (Mr3Start, chunk_38, given the race's mode, laps and kind: the bikes
// made, placed and set up, the ghost's and the replay's recorders, then
// Mr3RaceInit) and entry 25 (Mr3SetupRace, chunk_37: the mode and laps, the
// cameras, the buffers). The places' boxes (m_pics) show the first three
// riders' places as they finish. m_replaying is set while a replay is played
// (m_replayInput its recorder of the controls); the ghost is gReplayPathPlayed
// (replay.h).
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
              int i); // its text i (gTexts, by the module's table at m_textIds)
char *Mr3TrackName(CModuleMr3 *o, int track); // the track's name (its text)
void RaceLoadSounds(void);
void Mr3ResetBike(CModuleMr3 *o, int k);
int Mr3SetupBike(CModuleMr3 *o, CobjetMotoHumain *s, int kind,
                 int k); // by kind: 1 a player's
int Mr3PlaceBike(CModuleMr3 *o, int k);
// The race's results put back from a demo's header: 0 without one
int Mr3ReplayRestore(CModuleMr3 *o, DemoHeader *c);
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
// gGameEntryOrder), an entry put on the track's section it's at, and the file's
// static initializer (its users count gMr3StaticUsers); chunk_37b's
// Mr3SetupRaceEnd, called at the end of Mr3SetupRace, is empty
void Mr3StoreEntryOrder(CModuleMr3 *o);
void RaceEntryFindSection(CModuleMr3 *o, RaceEntry *b);
void Mr3StaticInit(void);
void Mr3SetupRaceEnd(CModuleMr3 *o);
// The race's frame (its vtable's entry 5, chunk_33): Mr3FrameBegin (the timer,
// the replay's controls, the players' flags, the entries counted), the HUD, the
// race's kind's own step, the bikes, the cameras, Mr3FrameRecord (the controls
// recorded and checked). Mr3EndCrashes ends the crashes when the module's
// m_restart asks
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
// gMr3MessageLines): the feed's line, or -1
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
// the wrong way's sign, and sign i (gSignImages) shown on player s's screen for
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

#ifndef LANGIMG_MR3_H
#define LANGIMG_MR3_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/faceanim.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/matrix.h"
#include "langimg/mesh.h"
#include "langimg/module.h"
#include "langimg/race.h"
#include "langimg/replay.h"
#include "langimg/rumble.h"
#include "langimg/svector.h"
#include "langimg/world.h"
#include <libgte.h>

// CModuleMr3, the race's module (kind 0x10, 0xD0C bytes), on CModuleKeep
// (module.h). chunk_27 has its constructor (it names the object
// "CModuleMr3"), its destructor and its first methods; the race chunks have
// the rest of its vtable (chunks 27-38), and chunks 04-05 sort the race's
// entries through it.

// A player's last gap at a gate (12 bytes, chunk_35's; its first two bytes are
// set to -1)
struct Mr3Pair {
  s8 m_behind;      // the racer behind
  s8 m_ahead;       // the racer ahead
  s8 m_behindPlace; // their places
  s8 m_aheadPlace;
  u32 m_behindTime; // their times at the gate
  u32 m_aheadTime;

  Mr3Pair() { m_behind = m_ahead = -1; }
};

// A box on the screen with a model drawn in it and two lines of text under it
// (0x5C bytes), one per entry at the module's m_pics: chunk_37 sets them up,
// chunk_58 moves them (Mr3Pic::MoveTo, Mr3Pic::Update) and draws them
// (Mr3Pic::Draw), chunk_32 draws those shown
struct Mr3Pic {
  Model *m_model;   // its model
  short m_cx, m_cy; // the model's centre
  short m_w, m_h;   // its size
  SVector m_box;   // where it goes: x, y, then its size there (drawn while both
                   // are > 0)
  SVector m_lines; // the lines' places: the first's x and y, then the second's
  SVector m_linesFrom;     // m_lines moves from here
  SVector m_linesTo;       // to here
  int m_line2Dx;           // added to the second line's x
  char *m_line1, *m_line2; // the lines
  void *m_font1, *m_font2; // their fonts
  SVector m_boxFrom;       // m_box moves from here
  SVector m_boxTo;         // to here
  int m_moveStart;         // when it started moving (gTimer.m_runTime)
  int m_moveTime;          // how long it takes
  short m_progress;        // how far along, in 4096ths
  short m_owner; // whose it is (the module's m_hudScreen, chunks 32 and 37)

  // Put at `at`, moved to `to` in `ms`, moved along, drawn (chunk_58)
  void SetPlace(SVector *at);
  void MoveTo(SVector *to, int ms);
  void Update();

  void Draw();
};
// A player's flags (the module's m_playerFlags): chunk_30's camera is live
// while b0 is set, and chunk_32 reads b0-b9
// The level's buffer for the controls' recorder (its root 45): ReplayInput::
// Alloc's words (0: allocated) and their count, in pairs
struct Mr3ReplayWords {
  u32 *m_words;
  int m_pairs;
};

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
  // bits 21-22: sequence 10 started, a second before the start
  // (CModuleMr3::ClockUpdate)
  unsigned m_lastSecondSeq : 2;
  unsigned m_stepRunning : 2; // set as the race's step starts, cleared with the
                              // clock's start and the end; never read
  unsigned m_clockOn : 2;
  int m_idx : 5; // the step, -1 for none (bits 27-31)
  Seq *m_seqs[11];
};

// The track's map (the module's m_map, an SDF object): where it's drawn (a 0x68
// x 0x40 quad), how the track is turned onto it, and its two textures
// (Vrm::s_table[33] and [34])
struct Backdrop;
#define TRACK_MAP_DOT_SIZE 8       // the dot's sprite, in pixels
#define TRACK_MAP_DOT_TEXTURE 33   // the dot's Vrm::s_table entry
#define TRACK_MAP_IMAGE_TEXTURE 34 // the map's
#define TRACK_MAP_WIDTH 0x68       // the map's image, in pixels
#define TRACK_MAP_HEIGHT 0x40
#define TRACK_MAP_DOT_COLOUR 0xF04020      // a racer's dot (BGR)
#define TRACK_MAP_PLAYER_DOT_COLOUR 0xFF40 // a player's
#define TRACK_MAP_LEADER_DOT_COLOUR 0xFF   // the leader's

struct TrackMap {
  short m_x, m_y;
  Matrix m_mat;        // 0x04: the track to the map
  VrmTexture *m_dot;   // 0x24: the racers' dot
  VrmTexture *m_image; // 0x28: the map

  // Placed at x, y, its textures from Vrm::s_table; drawn: the map, and a dot
  // for each racer in the race (trackmap.cpp)
  void Init(int x, int y);
  void Draw();
};

// The race's script (the module's m_script, one of the race file's roots;
// chunk_32): the steps the race's end goes through, each of a kind and a length
// (ms, -1 for none) counted down in m_left: 0 a wait, 1 the places hidden, 2
// and 4 the player's bike given to the AI (m_entry and m_bike keep it; 3 and 4
// give it back), 5 the winning camera, 7 and 9 sequences, 8 a wait for the end,
// 10 the HUD's messages gone. Chunks 34-35 set the steps (Mr3Script::Set), 33
// and 36b step them A bike's AI tuning (0x34 bytes, CModuleMr3::m_aiTunings, by
// bike): what MotoAi::Setup (motoai.cpp) scales by the track's skill into the
// AI's settings (MotoAi's fields of the same names; m_group and the start's not
// scaled)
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
// owns. Its only instance is racesetup.cpp's file-scope gMr3Static, built and
// destroyed by that file's static initializer and finalizer (GCC's, under
// __sngMr3Static); nothing else reads it, so what it is isn't known (#162).
// Outside extern "C": inside it GCC drops the finalizer's destructor call.
struct Mr3Static {
  // Its flags: the constructor sets the first 12 bits to 1 and clears the
  // next two pairs (named by their bit, as m_unused08 by its offset); nothing
  // reads them, and nothing writes the top 16 bits
  struct {
    unsigned m_unused0 : 12;
    unsigned m_unused12 : 2;
    unsigned m_unused14 : 2;
    unsigned : 16;
  } m_flags;
  ModelMesh *m_mesh; // deleted with it
  int m_unused08;    // only written, never read
  u8 m_pad0C[0x1C];
  void *m_buffer; // only freed (and cleared): nothing allocates it by name

  Mr3Static();  // chunk_58 (screenlist.cpp)
  ~Mr3Static(); // its mesh and buffer freed
};

// The level's bike models (CModuleMr3::m_lods, one of its SDF roots): what
// CModuleMr3::BikeDraw (chunk_38) draws by detail and selection, and the
// rider's poses RaceEntry::Animate reads
struct Mr3BikeModels {
  u8 m_pad00[4];
  Pose m_poses[9]; // 0x04: [1] the pose put back, [8] the one set by ids
  u8 m_pad100[0x190];
  struct AnimModel *m_models[1][2]; // by detail, then selection
  FaceAnim m_faces[2][2];           // 0x298: the faces' animations

  // The faces' animations of selection s (racebikes.cpp's inline)
  inline FaceAnim *Faces(int s);
};

struct Mr3ScriptStep {
  // What the step does (Mr3Script's Start, Update and EndStep)
  enum {
    KIND_WAIT,        // m_length ms (or until the intro's skipped)
    KIND_HIDE_PLACES, // the places hidden
    // the first player's entry arrived first: the AI drives its bike (the
    // ghost's) for m_length ms, to the victory music
    KIND_VICTORY_LAP,
    KIND_VICTORY_LAP_END, // on from KIND_VICTORY_LAP, then the bike given back
    KIND_AUTOPILOT,       // as KIND_VICTORY_LAP whatever its place, no music
    KIND_STOP_BIKES,      // the first player's entry arrived: the bikes stopped
                          // while the camera swings
    KIND_NOTHING,
    KIND_SEQ,       // the steps' sequence 8 run to its end
    KIND_WAIT_OVER, // m_length ms, then until the race is over
    KIND_WAIT_SEQS, // until the sequences have ended
    KIND_WAIT_HUD   // until the HUD's end texts are gone
                    // (MR3_HUD_END_TEXT)
  };

  int m_kind; // KIND_*
  int m_left;
  int m_length;
  RaceEntry *m_entry;
  CobjetMotoHumain *m_bike;
};
struct Mr3Script {
  Mr3ScriptStep *m_steps;
  int m_cur; // the current step, -1 for none
  int m_count;

  void Stop(CModuleMr3 *o); // the current step ended, none current
  void Set(int i, int kind, int length, RaceEntry *b, CobjetMotoHumain *c);
  // The first step from i that starts: 0 when there's none
  int Start(CModuleMr3 *o, int i);
  int EndStep(CModuleMr3 *o);
  int Update(CModuleMr3 *o); // the current step's frame: 0 once all are done
  Mr3ScriptStep *Current();
};

// What the race module is made and started with (CModuleMr3::Start,
// CModuleMr3::SetupRace): its display, the race's mode, laps and kind
struct Mr3RaceArgs {
  int m_display; // the display (ModuleMsg's m_arg: CModule::Create)
  int m_mode;    // the race's m_mode
  int m_laps;
  int m_kind; // the race's m_trackKind (Race::TrackKind's)
};
// The race's arguments the menu and race modules post (raceslots.cpp's .sbss,
// a Mr3RaceArgs's words, posted by gMr3RaceArgs's address: gMr3RaceArgs the
// display, then the race's mode, its laps and its course's kind)
extern int gMr3RaceArgs, gRaceArgsMode, gRaceArgsLaps, gRaceArgsCourseKind;

// The level's demo header (its root 46, the module's m_demo; 0x134 bytes): the
// settings and results of the race its demo replay was recorded in, put back
// by Race::SettingsRestore (chunk_29) and CModuleMr3::ReplayRestore (chunk_38)
struct DemoLapTimes {
  u32 m_times[5][8]; // the race's m_endLapTimes
};
struct DemoHeader {
  u8 m_pad00[4];
  ReplayDemoSeats m_seats;      // 0x04: gGameState.m_seats'
  ReplayDemoWords m_entryOrder; // gGameState.m_entryOrder's
  DemoLapTimes m_lapTimes;      // 0x40
  int m_track;                  // 0xE0: gGameState.m_track's
  int m_mode;                   // gGameState.m_mode's
  int m_raceMode;               // 0xE8: Mr3RaceArgs::m_mode's
  int m_twoPlayers;             // gGameState.m_twoPlayers'
  int m_frames;               // 0xF0: the controls' recorder's frames recorded
  int m_size;                 // 0xF4: the replay buffer's size (0: no demo)
  Record m_bestLap;           // 0xF8: the race's m_bestLap
  int m_endClock;             // the race's m_endClock
  ReplayDemoWords m_endTimes; // the race's m_endTimes
  int m_bike;                 // 0x11C: gGameState.m_bike's
  int m_difficulty;           // gGameState.m_difficulty's
  int m_aiSkill;              // gGameState.m_aiSkill's
  u8 m_pad128[4];
  int m_laps;     // gGameState.m_laps's
  int m_randSeed; // the race's random seed (gRaceSeed's)
};

// The level's export buffer's split (its root 47, gMr3BufferSizes; chunk_29
// defines the pointer): the skid marks' part and the controls' recorder's, in
// 8-byte units
struct Mr3BufferSizes {
  int m_pad00; // no use as a field (only its place in the struct)
  int m_skidMarks;
  int m_replay;
};

// The level's restart points (its root 50, the module's m_restarts; the trial
// levels'): a path per AI entry
struct Mr3Restarts {
  int m_count;
  RacePath *m_paths;
};

// The HUD's id of the first player's end text (CModuleMr3::ShowFinish's
// message; each player's this plus the player)
#define MR3_HUD_END_TEXT 3

// How many players a race has (the per-player arrays: m_cameras, m_camMode)
#define MODULE_MR3_PLAYER_COUNT 2

struct CModuleMr3 : CModuleKeep {
  // A player's row of screens (ScreenList): its panel's, feed's, HUD's, an
  // unused one's and its view's, from the row's first (Attach)
  enum { ROW_PANEL, ROW_FEED = 2, ROW_HUD, ROW_UNUSED = 6, ROW_VIEW };
  // A bike's detail in a view (BikeDraw's, RaceEntry::m_lod; racedraw.cpp
  // picks it by its distance): its model alone far off, its animation near
  // (DETAIL_NEAR with Mr3BikeModels' selection 1, DETAIL_NEAREST with 0)
  enum {
    DETAIL_FARTHEST,
    DETAIL_FAR,
    DETAIL_NEAR,
    DETAIL_NEAREST,
    DETAIL_HIDDEN // out of the view
  };
  // The players' cameras' modes (m_camMode; CModuleMr3::CameraUpdate)

  enum {
    CAM_BODY,   // a body's (m_bodies): the entry isn't a player's
    CAM_FOLLOW, // following the bike (CModuleMr3::CameraFollow)
    CAM_CHASE,  // a chase camera kept at its distance (CModuleMr3::CameraChase)
    CAM_OBJECT, // an object's (the intro's characters, m_chars)
    CAM_POINT,  // about a point (m_camPointX-Z)
    CAM_TRACK,  // the track's cameras (m_trackCam)
    CAM_PATH,   // along the track camera's path
    CAM_COCKPIT, // the cockpit's (Cockpit::PlaceCamera)
    CAM_EYE,     // from the rider's eyes
    CAM_REAR     // looking back (BikeControls::m_rearView)
  };
  CModuleMr3();
  ~CModuleMr3();
  int *m_drawCount; // how many objects to draw from m_objects (racedraw.cpp;
                    // the level's root 18)
  u8 m_pad88[0x14];
  Rumble m_rumble;               // 0x9C: the pads' vibration (rumble.h)
  Mr3Restarts *m_restarts;       // 0xAC: the level's root 50
  int m_unusedRoot44;            // the level's root 44, never read
  Mr3ReplayWords *m_replayWords; // the level's root 45: the controls'
                                 // recorder's words (CModuleMr3::SetupRace)
  CModuleGameMenu *m_gameMenu;   // the game menu's (its m_mr3 is this module)
  // The players' screens, by player (each a row of the display's screens,
  // CModuleMr3::Attach): the 3D view (+7), the HUD's texts and sprites (+3),
  // the feed (+2); m_panelScreen (+0) and m_unusedDC (+6) aren't read for the
  // race
  int m_viewScreen[2];
  int m_hudScreen[2];
  int m_panelScreen[2];
  int m_feedScreen[2];
  int m_unusedDC[2]; // only written, never read
  int m_kindSeen[3]; // a flag per object kind (Seq::Step: the object flags' top
                     // bits 1-3), cleared each frame
  u8 m_unusedF0[0x200];            // cleared when made, never read
  struct BikeControls *m_controls; // the two players' controls
  int m_restart;    // the race to be reset (the game menu's restart, chunk_24):
                    // CModuleMr3::EndCrashes does it
  int m_startCount; // how many times the race was started (chunk_36c)
  DemoHeader *m_demo; // 0x2FC: the level's root 46
  int m_recordFrame;  // the frame ran unpaused: its controls recorded and
                      // checked (chunk_33)
  int m_replaying;    // a replay is played
  struct ReplayInput *m_replayInput; // its recorder of the controls (replay.h)
  int m_keptView; // the first player's view kept over a replay, or -1
  struct HudFeed *m_feeds[2]; // the players' HUD feeds (hud.h)
  int m_keptMode; // chunk_33's copies of the race's mode, kind and laps
                  // (written, never read)
  int m_keptKind;
  int m_keptLaps;      // only written, never read
  int m_racing;        // the entries racing
  int m_playersRacing; // the players' (kind 1) racing
  int m_screens; // the screens: 2 with two players (the race's flags & 0xA8)
  u8 m_pad330[0x14];
  int m_freeSlot; // the objects' list's free slot (chunk_37b, as it adds the
                  // bikes)
  int m_ended; // set once the race is over (CModuleMr3::Stop): no more frames
  // the frustum's far distance kept, not scaled by the world views' load
  // (Frustum::SetView); only cleared
  int m_fixedFar;
  u8 m_pad350[4];
  int m_unused354; // set when made, never read
  int m_reset;     // the race was just reset (CModuleMr3::RaceReset), until the
                   // frame's end
  int m_paused;    // gTimer.m_paused, for the frame
  Mr3Pair m_gaps[2]; // each player's last gap to the racer ahead or behind, at
                     // a gate (racestep.cpp)
  Race *m_race;      // 0x378
  short *m_textIds;  // the module's texts' ids in gTexts (CModuleMr3::Text)
  short
      m_bikesStep; // the bikes are stepped this frame (CModuleMr3::BikesFrame)
  short m_bikesState; // 1 the bikes stepped with their sounds, 0 stopped (the
                      // race's end), < 0 counting up to 0
  int m_unused384;    // cleared when made, never read
  struct Motor *m_motors;    // the motors (motor.h), by slot
  int m_unusedRoot33;        // the level's root 33, never read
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
  SVector m_picFrom, m_picTo, m_picLinesFrom, m_picLinesTo;
  short m_picFont1, m_picFont2; // the two fonts' indices (chunk_37)
  int m_animList;               // the race's animations (AnimList)
  Mr3BikeModels *m_lods;        // the bikes' models by detail (an SDF root)
  struct Cockpit *m_cockpit;    // 0x3E8: the player's (cockpit.h; given to its
                                // entry, chunk_31)
  Track *m_track;               // the track (Track::Reset)
  int m_unused3F0;              // cleared when made, never read
  int m_traffic;                // the traffic (traffic.h)
  // The players' cameras' settings, by player (chunk_30): the distance, the
  // pitch and yaw, a third angle (CModuleMr3::SetCameraAngles; never read), the
  // point looked at (x, y, z, in 4ths), the mode, and the frames its speed is
  // not taken (counted down)
  int m_camDistance[2];
  int m_camPitch[2];
  int m_camYaw[2];
  int m_camRoll[2]; // the third angle: only written, never read
  int m_camPointX[2];
  int m_camPointY[2];
  int m_camPointZ[2];
  int m_camMode[2];
  s8 m_camCut[2];
  Camera *m_cameras[2]; // the players' cameras (chunk_30)
  // The HUD screens' cameras (by player, then screen 2's), placed at a matrix
  // and a position (chunk_37b's CModuleMr3::Start)
  Camera *m_hudCameras[3];
  int m_focal;     // the views' screens' focal length (the race's settings)
  int m_unused454; // and their m_unusedF4 (0x1000, or the settings'
                   // m_unused558)
  struct TrackCamSet *m_trackCams; // the track's cameras (trackcam.h)
  struct TrackCam *m_trackCam;     // the track camera in use (trackcam.h)
  // the level's root 35: its first word -1 keeps the steps' sequences from
  // starting (CModuleMr3's step in raceclock.cpp); what else it holds isn't
  // known
  int *m_stepSeqsOn;
  struct Cobjet **m_chars; // the players' characters (chunk_38)
  int m_lastPlace[2];  // by player: chunk_35 keeps the first player's place,
                       // chunk_29 clears them
  s8 m_playerEntry[2]; // the players' entries (chunk_17)
  struct MotoBase *m_bodies[2]; // the bodies the players' cameras follow
                                // (chunk_30)
  u8 *m_buffer;     // the skid marks' and the replay's memory (chunk_37b)
  int m_bufferSize; // its size (the level's export with it; never read)
  TrackMap *m_map;  // the track's map
  union {
    Mr3Flags m_playerFlags[2]; // the players' flags
    u32 m_playerFlagWords[2];  // the same, as words (set and tested at once)
  };
  int m_hudRedraw;     // the HUD's labels drawn anew, not their stored packets
                       // (HudLayout::Draw's stored)
  Mr3Script *m_script; // 0x494
  Mr3Step *m_steps;
  Frustum m_frustums[2];    // the players' views'
  Frustum m_hudFrustums[3]; // the HUD screens'
  ModelMesh m_mesh;         // chunk_56's
  int m_unusedC5C;          // cleared when made, never read
  Backdrop *m_backdrop;     // the sky (backdrop.h, chunks 64-65)
  TrackBumps *m_bumps;      // the track's bumps (chunk_38)
  int m_viewScale;     // Camera::SetGteMatrix's scale (raceframe.cpp); always 1
  CollSurface *m_coll; // the ground's collision surface
  World *m_world;      // the level's ground (SDF root 6)
  HudSprite m_signs[2]; // the signs shown, by player (CModuleMr3::ShowSign)

  // Its virtual functions in its own file (chunk_27a): its display turned on
  // and off, attached, detached (the display's hook, the rumble and the HUD
  // feeds stopped), stopped (the race's sounds, the frustum, the replay paths
  // and the level's visible lists freed, then FreeBikes), destroyed (the
  // cameras deleted) and its bikes freed. Stop and Destroy first put back the
  // five globals CModuleKeep keeps. Its file's static initializer constructs
  // the two replay paths and gWorldViews (the users counted), the finalizer
  // destructs them
  int DisplayOn();
  int DisplayOff();
  int Attach(int chooseLayout);
  int Detach();
  void Stop();
  void Destroy();
  void Ignore(); // empty (chunk_33)
  // Its own virtual functions (after CModule's): the race set up for its
  // arguments (chunk_37, Start calls it) and its bikes freed (Stop calls it)
  virtual int SetupRace(Mr3RaceArgs *c);
  virtual void FreeBikes();
  // The players' cameras (chunk_30). Player i follows entry entryIndex
  // (CModuleMr3::SetPlayerEntry, -1 for none); its camera's view kind
  // (Camera::VIEW_*) set, stepped back or reset, and its pitch and yaw
  // (m_camPitch, m_camYaw; m_camRoll written, never read), its point
  // (m_camPointX-Z) and distance (m_camDistance) kept by player. Each frame
  // (CModuleMr3::CamerasUpdate, CModuleMr3::CameraUpdate) the camera's mode
  // (m_camMode) is chosen: from the bike (CModuleMr3::CameraModeFromBike), an
  // object's or the track's cameras (CAM_*); then its mode's update runs
  int SetPlayerEntry(int i, int entryIndex);
  void CamerasReset();
  void SetCameraAngles(int i, int pitch, int yaw, int roll);
  void SetCameraDistance(int i, int distance);
  void CameraPrevView(int i);
  void SetCameraView(int i, int kind);
  void CameraDefaults(int i);
  void CamerasUpdate();
  void CameraModeFromBike(int i, RaceEntry *b);
  int CameraChooseMode(int i); // 0 when player i's camera isn't shown
  // Each mode's update: CAM_TRACK's (0 when no track camera sees the bike),
  // CAM_OBJECT's, CAM_POINT's, CAM_BODY's, CAM_REAR's, CAM_EYE's, CAM_PATH's,
  // CAM_FOLLOW's and CAM_CHASE's
  int CameraTrack(int i);
  void CameraObject(int i);
  void CameraAtPoint(int i);
  void CameraBody(int i);
  void CameraRearView(int i);
  void CameraEyeView(int i);
  void CameraPath(int i);
  void CameraFollow(int i);
  void CameraChase(int i);
  void CameraUpdate(int i);
  // The players' views (chunk_30): a camera's look and view matrices set and a
  // frustum turned to its matrix (o unread); each shown player's
  // (m_playerFlags' bit 0) frustum (m_frustums) from its screen's camera
  // (chunk_33, each frame); a camera's view made the one in use (gViewMatrix; o
  // unread, chunk_32 before each view's drawing)
  void ViewFrustum(Camera *camera, Frustum *frustum);
  void UpdateFrustums();
  void UseCamera(Camera *c);
  // The racers along the progress gauge (chunk_57; racehud.h)
  void ProgressGaugeDraw(struct Display *v);
  // "PAUSE" blinking on the screen (racehud.cpp)
  static void DrawPauseText();
  int RaceQuitToMenu(CModuleGameMenu *m);
  int RaceNext(CModuleGameMenu *m);
  // Empty (chunk_33); CModuleMr3::Stop's first call
  void QuitHook();
  int Create(int *args); // CModuleKeep::Create, then the texts set
  int RaceInit();
  void ResetEntry(RaceEntry *b, int n, int k); // on grid place k
  void PlaceOnGrid(RaceEntry *b, int n, int k);
  void KeepGhost(); // the race's path kept as the next ghost
  // The race's results kept as named values (the game's "GameMode",
  // "NbPlayers"...): only the value is stored
  void SetVar(const char *name, int *var, int value);
  // The race over: the ranking kept, then the next module (the championship's
  // next race or the menu: chunk_29's CModuleMr3::RaceNext,
  // CModuleMr3::RaceQuitToMenu)
  void EndRace();
  void ShowGhost(); // the ghost's entry in the race while there's one
  // An entry's finish shown; its callers pass the entry's index too, which
  // it reads from the entry instead
  int ShowFinish(RaceEntry *e, int index);
  void PlacesLayout();
  void ShowPlace(u32 i, int k); // box i on player k's screen
  void HidePlace(u32 i);
  void HidePlaces();
  void ClearPlace(int i);
  // Its texts (Text's i), as the results pages show them
  enum {
    TEXT_TEAM_RIDERS = 4,     // after a team's count of riders
    TEXT_FIRST_COUNTRY = 0xE, // the teams' countries from it (Team::m_text)
    TEXT_PLACE = 0x23,
    TEXT_TIME = 0x24,
    TEXT_OUT = 0x29,       // an eliminated entry's time
    TEXT_SCORE = 0x2B,     // a freestyle's
    TEXT_FINAL_LAP = 0x2D, // one lap left
    TEXT_BEST_LAP = 0x2E,
    TEXT_POINTS = 0x31, // after the points
    TEXT_LAP = 0x4B,    // after one lap
    TEXT_LAPS = 0x4C    // after a count of laps
  };
  char *Text(int i); // its text i (gTexts, by the module's table at m_textIds)
  char *TrackName(int track); // the track's name (its text)
  void ResetBike(int k);
  int SetupBike(CobjetMotoHumain *s, int kind, int k); // by kind: 1 a player's
  int PlaceBike(int k);
  // The race's results put back from a demo's header: 0 without one
  int ReplayRestore(DemoHeader *c);
  int ReplayRecord(); // the player's controls recorded for the frame
  int ReplayPlay();   // and played back: the frame's event, or -1
  void ReplayCheck(); // the bike's position checked against the recording's
  int RaceEntryHitWalls(RaceEntry *b);
  // The race's draw (its Draw, chunk_32): the bikes for each view,
  // the cheat's bits, the text, the time left, each view's text
  // (CModuleMr3::PlayerHudLayout, player i's HUD layout, is declared in
  // racehud.h)
  int Draw();
  void DrawBikes(struct Display *s);
  void DrawText();
  void DrawTimeLeft();
  void DrawViewText(int i);
  // chunk_36c: the race's entries in order (those of kind 2, then 1, then -1s:
  // gGameState.m_entryOrder), an entry put on the track's section it's at (the
  // file ends with GCC's static initializer, gParticles'); chunk_37b's
  // CModuleMr3::SetupRaceEnd, called at the end of CModuleMr3::SetupRace, is
  // empty
  void StoreEntryOrder();
  void RaceEntryFindSection(RaceEntry *b);
  void SetupRaceEnd();
  // The race's frame (its Frame, chunk_33): CModuleMr3::FrameBegin
  // (the timer, the replay's controls, the players' flags, the entries
  // counted), the HUD, the race's kind's own step, the bikes, the cameras,
  // CModuleMr3::FrameRecord (the controls recorded and checked).
  // CModuleMr3::EndCrashes ends the crashes when the module's m_restart asks
  int Frame();
  int FrameBegin();
  void CountEntries(); // the entries racing, the players', the screens
  int StartSeqs();     // the places' boxes laid out, the sequences of
  // mode 2 started
  int FrameRecord();
  int EndCrashes();
  // A player's view (chunk_33): the scene drawn (CModuleMr3::DrawView: the
  // ground scanned, the cells' and the objects' marked to draw), the shadows
  // set up (CModuleMr3::InitShadows, at the start) and drawn, and the HUD's
  // parts: the dashboard, the next checkpoint marked, the points, the
  // slipstream's arrows, the crouch's gauge
  void DrawView(int i);
  void ScanGround();
  void MarkCells(WorldCell **z, int n);
  void MarkObjects();
  void InitShadows();
  void DrawShadows();
  void ShowDashboard(int i, struct HudLayout *layout);
  void MarkNextPoint(int i);
  void DrawPoints(int i, RaceEntry *b);
  void DrawSlipstream(int i);
  void DrawCrouch(struct Display *g, int i, int a);

  // The slipstream's sprites (DrawSlipstream; raceframe.cpp's .data): by
  // player, their frame (in 4ths, to 16; -1 at RaceReset) and its step by the
  // strength, where each of the four images goes, and the images
  // (Vrm::s_table's, got at the first draw, cleared at RaceReset). The images
  // are four objects, walked from the first's address: an array (16 bytes, not
  // small data to cc1 at -G8) moves DrawSlipstream's address load (9
  // instructions differ)
  static int s_slipstreamFrame[2];
  static short s_slipstreamStep[2];
  static int s_slipstreamOffsets[4][2];
  static int s_slipstreamImage0, s_slipstreamImage1, s_slipstreamImage2,
      s_slipstreamImage3;

  // A message on player i's feed for ms, with the image of its kind (0-4,
  // s_messageLines): the feed's line, or -1
  int Message(const char *s, int ms, u32 i, int kind, int colour, int d);
  // The race's states (the race's m_kind, chunks 33-36c): 1 the intro's
  // sequences (CModuleMr3::IntroUpdate, CModuleMr3::NextIntroSeq), 2 the
  // countdown (CModuleMr3::StartCountdown), 3 racing (4 in a replay:
  // CModuleMr3::StartRacing, CModuleMr3::RaceStart), 5-8 the race's end by its
  // kind. CModuleMr3::ClockUpdate runs the race's clock and its time limit;
  // each entry's time (CModuleMr3::EntryAddTime), its gates
  // (CModuleMr3::EntryPassGate: the split, CModuleMr3::EntryGateTime, and the
  // gap to the racer ahead), its laps (CModuleMr3::EntryLapDone,
  // CModuleMr3::LapRestart in a ghost race) and its finish
  // (CModuleMr3::EntryFinished). CModuleMr3::RaceOver keeps the times, the
  // records and the results
  void StartCountdown();
  void StartRacing();
  void EntryFinished(RaceEntry *b, int k);
  void RaceOver();
  int NextIntroSeq();
  int IntroUpdate(); // nonzero once it's over
  int ClockUpdate();
  int EntryAddTime(int k);
  // A time added to *p, kept under 0x36EE7F (raceclock.cpp's inline)
  static inline void AddTime(u32 *p, u32 dt);
  int EntryPassGate(int k, RaceEntry *b);
  void EntryLapDone(int k, RaceEntry *b);
  void LapRestart(int k, RaceEntry *b);
  void EntryGateTime(int k, RaceEntry *b, int gate, int gap);
  int RaceStart();
  // The bikes' frame (chunk_35): the AI's, each bike's, their sounds and smoke,
  // their collisions and slipstreams, the places; the sounds' listeners
  int BikesFrame();
  int AiFrame();
  void BikeEffects();
  void Collide();
  void Slipstream(RaceEntry *a, RaceEntry *b, int d);
  void UpdatePlaces();
  void SoundsUpdate(int all);
  void RestartSounds();
  // Each state's step (chunks 36-36c, from CModuleMr3::Frame): 2 the countdown
  // (nothing to do), 3 and 4 racing (over once no player or AI races), 5-6 and
  // 7-8 the race's end (CModuleMr3::EndUpdate: the results and the end's
  // script; then the results' menu, CModuleMr3::EndMenu or, in a championship
  // or a series, CModuleMr3::EndMenuRanked). CModuleMr3::RaceReset sets the
  // race up again (from CModuleMr3::EndCrashes)
  int CountdownUpdate();
  int RacingUpdate();
  int EndUpdate();
  int EndMenu();
  int EndMenuRanked();
  void RaceReset();
  int StartIdle(); // the players still at the start given their idle pose
  // An entry along the track's sections (its section, point and lap; chunk_36),
  // the wrong way's sign, and a sign (gSignImages) shown on the player's
  // screen for ms
  int EntryFollowTrack(int index, RaceEntry *entry);
  void WrongWay(int index, RaceEntry *entry, TrackSection *section);
  void ShowSign(int sign, int player, int ms);
  void SetBikeLods(int i);
  void SetObjectLods(Cobjet *c);
  // The cheats' debug bits drawn (racedraw.cpp; this unread)
  void DrawCheatBits();
  // The level's file name (raceslots.cpp: track i's name, the bike's suffix
  // and the two players' (twoPlayers 1), in gMr3LevelFileName; the mode
  // unread) and its VRM file's (modulemr3.cpp; Data\Final\<name><suffix>.Vrm,
  // in gTextWork: the same arguments, only the number read)
  static char *LevelFileName(int i, int mode, int twoPlayers);
  static char *VrmFileName(int track, int mode, int twoPlayers);
  // The game's options into the players' pad handlers (their configurations)
  // and vibration, and the ports polled (one or two players); this unread
  // (racebikes.cpp)
  void ApplyOptions();
  // An animation's wheels' and parts' positions kept (f's flags) and its
  // two-bone chains solved (racebikes.cpp; this unread)
  void SolveChains(Anim *o, int f);
  // Player i's HUD layout for the race's mode and state (chunk_32)
  struct HudLayout *PlayerHudLayout(int i);
  // Started (chunk_38), given the race's arguments (Mr3RaceArgs)
  int Start(int *args);
  // An entry's controls from its pad (or the replay) into f, and recorded
  // (chunk_38); its physics step; its bike drawn (chunk_40)
  void RaceEntryControls(struct MotoState *s, RaceEntry *b);
  int RecordControls(int f, BikeControls *c);
  int RaceEntryStep(RaceEntry *b);
  // (eye: the view's camera; prev: the camera of the view that drew it
  // before, its pose then kept)
  void BikeDraw(int index, RaceEntry *entry, Camera *eye, Camera *prev,
                int detail, int draw);
  // The race script's variables' and sequences' names (raceclock.cpp's data,
  // in this order; declared unsized, so none is taken for small data)
  static char s_finalPositionName[], s_pointsRankingName[],
      s_endOfRaceStatusName[], s_bonusName[], s_updateTop5Name[];
  static char s_replayPresentName[], s_replayStartingName[],
      s_replayBestLapName[], s_replayClasTourName[], s_replayReplayName[];
  // The panel images Message gives a message, by kind (raceframe.cpp's data)
  static int s_messageLines[];
  // The bikes' objects' name ("n_motoX", the place in X; raceplaces.cpp)
  static char s_motoXItem[];
  // The race's intro is over (raceplaces.cpp's .sbss: a common, the name
  // keeps psylink's order; Mr3Script::EndStep sets it)
  static int s_introDone;
  // The replay paths (replay.h; modulemr3.cpp's commons, their names in
  // psylink's order with their sentries'): the ghost played back, and the
  // player's path recorded
  static ReplayPath s_ghostReplay, s_recordingPath;
  // File inlines: the bump under a point (racebikes.cpp), a feed's message
  // (raceframe.cpp), the players' entries and fog (racecamera.cpp), the
  // recorder's words (racesetup.cpp), a racer put back (racestep.cpp)
  int BumpAt(CollPos *c, Vector3 *p);
  int FeedAdd(u32 i, const char *a, int b, int img, int c, int d);
  s8 *PlayerEntries();
  u32 *ReplayWords();
  void RestartRacer(RaceEntry *b, TrackSections *t, int n);
  void SetFogViews(int i, int far, int viewAngle);
};

// The race's module while its Start, Draw or Frame runs
// (chunk_38's CModuleMr3::Start, chunk_32's CModuleMr3::Draw, its draw, and
// chunk_33's CModuleMr3::Frame, its frame): each sets it to gModuleAdding first
// and clears it at the end
extern CModuleMr3 *gRace;
// When set, the player's bike crashes on the next race frame (racestep.cpp
// clears it; nothing sets it: a debug flag)
extern s8 gForcePlayerCrash;
// The level's root 11 (raceslots.cpp's export table), never read
extern int gLevelRoot11;
// The race module's files' globals that more than one of them reads, each
// defined in one of them (its own declaration kept there, docs/data_map.md)
extern int gReplayIntroSkipFlag; // a kind-4 replay's intro skipped (the
                                 // panels end)
extern int gRacePicAspects[2];   // the pictures' aspects (w / -h)
extern int gReplayCaptionEntry;
extern int *gCamViewHeights, *gCameraViewDistances; // racecamera.cpp's
// The bike's suffix in the level's file names ("b" for the second bike, or
// none; modulemr3.cpp's)
extern char *gBikeSuffix;

// The first byte of chunk_70b's 12 (gWidescreen, a u8[12] there, defined under
// a second name): CModuleMr3::Attach sets it when the settings' m_108 is clear
// (the views' lenses' ratio 0x30000 / 36, not 0xC000 / 12); chunks 03 and 65
// read it
extern s8 gWidescreen;

// The race set up and started (chunks 37-38): CModuleMr3::Create,
// CModuleMr3::Start (chunk_38, given the race's
// mode, laps and kind: the bikes made, placed and set up, the ghost's and the
// replay's recorders, then CModuleMr3::RaceInit) and then
// (CModuleMr3::SetupRace, chunk_37: the mode and laps, the cameras, the
// buffers). The places' boxes (m_pics) show the first three riders' places as
// they finish. m_replaying is set while a replay is played (m_replayInput its
// recorder of the controls); the ghost is CModuleMr3::s_ghostReplay.
// An entry's bike's model parts, or an object's, set from the race's m_info
// (chunk_38)

#endif

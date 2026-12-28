#ifndef LANGIMG_RACE_H
#define LANGIMG_RACE_H

#include "common.h"
#include "langimg/anim.h"
#include "langimg/crashbody.h"
#include "langimg/shadow.h"
#include "langimg/timer.h"
#include "langimg/vector.h"
#include "psyq.h"

extern "C" {

// A race entry (0x568 bytes; Race::m_entries)
struct RaceEntry;
struct TrackGateList;
// A bike (motobase.h): MotoBase, what every entry has, and the AI's, MotoAi
struct MotoBase;
struct MotoAi;

// A bike's place on the track, between two of its gates (0x6C bytes, at the
// bike's 0x1B4; RacePosInit sets it unknown)
struct RacePos {
  RaceEntry *m_next; // around the ring of racing entries, by distance
  RaceEntry *m_prev;
  RaceEntry *m_lastPrev; // m_prev last frame
  RaceEntry *m_ahead;    // the entry one place ahead, or 0
  RaceEntry *m_behind;   // 0x10: the entry one place behind, or 0
  Vector3 m_n1;          // 0x14: the plane of the point behind (its heading)
  int m_d1;              // 0x20: and its distance
  int m_s1;              // 0x24: how far past it
  int m_frac;            // 0x28: between the two points (4.12)
  Vector3 m_n2;          // 0x2C: the plane of the point ahead
  int m_d2;              // 0x38
  int m_s2;              // 0x3C: how far before it
  int m_sec1, m_pt1;     // 0x40: the point behind's section and index
  int m_sec2, m_pt2;     // 0x48: the point ahead's
  int m_lastDist;        // the last frame's m_dist
  int m_dist;            // 0x54: along the track
  int m_58;
  int m_lane;      // 0x5C: the racing line it follows (chunk_43)
  int m_place;     // 0x60: its place in the race (0 first)
  int m_groupRank; // its place among its AI group
  int m_placed;    // set once its gates are found
};

// A point of an entry's path (32 bytes; chunks 31-33): where it goes and its
// times
struct RacePathPoint {
  Vector3 m_pos;
  SVECTOR m_angles; // the bike's there (chunk_32 puts it back with them)
  u16 m_14[4];      // chunk_32 reads the time limit from it, by gGameDifficulty
  int *
      m_1C; // what shows it (chunk_33 sets and clears bit 1 of its second word)
};
// An entry's path: its points (chunk_31 sets it)
struct RacePath {
  int m_count;
  RacePathPoint *m_points;
};

// A team of the game's file (one of its roots, gTeams; 20 bytes): its name,
// what its riders' records are made with (an entry's m_4C points at it;
// chunk_36b sets it), its text (from 0xE, -1 for none) and its riders
// (chunk_24)
struct Team {
  char *m_name;
  int m_04;
  int m_record;
  int m_text;
  int m_riders;
};
extern Team *gTeams;
// The names the menus' "f_team" entries show (another root of the game's file,
// gTeamNames; 12 bytes): by a seat's bike (Seat::m_01) or a race entry's m_50
// (chunk_24)
struct TeamName {
  char *m_name;
  u8 m_04[8];
};
extern TeamName *gTeamNames;

// What the race's m_0C points to, and each entry's m_2C (chunk_31 copies it):
// only these fields are read. Plain name: what it is isn't known
struct RaceInfo {
  u8 m_00[0x100];
  s8 *m_100; // its byte set: an entry is placed on the track (Mr3PlaceBike)
  u8 m_104[0x10];
  int m_parts[2]; // 0x114: the bikes' parts, by detail (Mr3SetObjectLods)
  u8 m_11C[0x2D0];
  int m_3EC; // the race's category: 1-4 the motor's kind 1 (MotoAiReset), 5-6
             // kind 0, where the rider does tricks (RaceEntryAnimate)
};

struct RaceEntry {
  union {
    int m_flags; // & 0x7E: its kind
    struct {
      unsigned m_b0 : 1;
      int m_kind : 5; // 1 and 3: a CobjetMotoHumain (chunk_31), 2: the AI's
      unsigned m_racing : 1; // bit 6: in the race (placed on the track)
      unsigned m_back : 1;   // bit 7: going the wrong way (chunk_36)
    } m_bits;
    u8 m_flagBytes[4];
  };
  u32 m_time;     // its time
  short m_grid;   // its place on the grid (RaceSetupSeats; chunk_42's start
                  // line, BikeDraw's colours)
  short m_0A;     // its index (RaceSetupSeatBikes; BikeDraw's face frames)
  short m_points; // its points
  short m_pointsToAdd; // points still to add to them (chunk_35)
  int m_lapProgress;   // its lap's progress (0x1000000 a lap)
  int m_14;            // m_lapProgress as RaceEntryLapProgress left it
  int m_18; // from m_pointsRun, by the race's m_14 and m_toLine (RaceSortPlaces
            // sorts by it)
  int m_pastLine;            // how far past the line
  short m_sec, m_pt;         // its section and point
  short m_lastSec, m_lastPt; // last frame's
  void *m_controls; // its player's controls (controls.h's BikeControls)
  RaceInfo *m_info; // the race's (Race::m_0C; chunk_31)
  MotoBase *m_bike;
  int m_topSpeed; // the highest speed it reached (chunk_35;
                  // RacePanelSetTopSpeed)
  int m_38;       // its player's screen's m_4C, or 0x110 (Mr3SetPlayerEntry)
  // Its distance from the start line, in points (chunk_36): from the start to
  // the line, and run since (-0x7FFF before it's known)
  short m_toLine, m_pointsRun;
  s8 m_lap;         // its lap (-1 before the start)
  s8 m_place;       // its place
  s8 m_nextGate;    // the next gate
  s8 m_index;       // its index in the race
  s8 m_playerIndex; // its player's index (chunk_42)
  s8 m_pastEnd;     // its section is the track's end (TrackFindPointBehind's)
  u8 m_46[2];
  char *m_name;     // its name (chunk_24)
  int m_recordName; // its team's m_record (its address; chunk_31), the name its
                    // record is made with (chunk_34)
  int m_team;       // its slot's (chunk_31's RaceEntrySetTeam); its team, or -1
                    // (chunk_24)
  // Its shadows (shadow.h; chunk_33 makes, moves and draws them): the bike's
  // (with its rider, or alone while the rider is thrown off) and the thrown
  // rider's
  Shadow m_shadows;
  Shadow m_riderShadow;
  Vector3 m_riderLo, m_riderHi; // the thrown rider's box (RaceEntryBox), its
                                // low and high corners
  Vector3 m_bikeLo, m_bikeHi;   // the bike's alone (its model's channel 0 and
                                // subtrees 1 and 0x15)
  Vector3 m_modelLo, m_modelHi; // its model's first subtree's (bike and rider)
  s8 m_riderShadowOn;           // m_riderShadow placed (read signed)
  s8 m_putBack;    // put back on the track this frame (its pose held)
  u8 m_airFrames;  // frames its bike has been off the ground
  s8 m_crashAsk;   // a crash asked for: > 0 at once, -1 to -4 its fall's kind
                   // (chunk_38 starts it), 0 none
  s8 m_crashStart; // the crash starts this frame (MotoCrash, MotoAiCrash)
  s8 m_crashing;   // the rider is thrown off (m_crash); -1 to -3 getting up
  s8 m_crashDone;  // the crash ended: put back on the track next frame
  u8 m_18B;        // only cleared (RaceEntryClearState)
  u8 m_18C[4];
  CrashBody m_crash;     // 0x190: its rider thrown off (crashbody.h)
  SVECTOR m_crashAngles; // MotoCrash's angles, for CrashBodyStart
  Vector3 m_crashPos;    // its place when it crashed (chunk_30's camera looks
                         // there)
  int m_crashPosKept;    // m_crashPos is kept
  void *m_cockpit;       // its cockpit view (cockpit.h's Cockpit)
  // The player's view (Mr3SetCameraView): the cockpit's (view 1, the bike
  // drawn with it), or view 0, from the rider's eyes (the bike not drawn);
  // kept while it crashes and put back after
  s8 m_cockpitView;
  u8 m_cockpitViewSaved;
  s8 m_eyeView;
  u8 m_eyeViewSaved;
  s8 m_horn;   // sound the horn (set with TrafficMakeWay; chunk_46 plays it)
  s8 m_hidden; // not drawn, nor its shadows (a track camera's flag 4)
  s8 m_trickState; // 0 none, 1 its trick's track playing, 2 half its points
                   // given (landed early)
  s8 m_startTrack; // a rider track to start (chunk_38), or -1
  // 0x328: its drawn model (chunk_38's BikeDraw draws it; chunk_43 writes its
  // channels' angles)
  Anim m_anim;
  AnimTrackPlayer m_player; // 0x360: plays the rider's tracks (chunk_38)
  Pose m_pose;              // 0x3A8: the rider's pose (chunk_08's)
  Pose *m_curPose; // 0x3C4: the pose m_anim is set to (m_pose, or the track's)
  int m_lod[2];    // by player: the detail it was last drawn at (chunk_32)
  u8 m_3D0;
  s8 m_trickSfx;       // the trick's sound played (half-way through it)
  short m_trickPoints; // the trick's points, added to m_pointsToAdd
  u32 m_landTime;      // the last time it was on the ground
  u32 m_trickTime;     // when the trick was asked for (in the air), or 0
  s8 m_chains;         // the chains to solve (BikeDraw's AnimSolveChains): the
                       // track's sound byte, 0xF riding
  s8 m_trick;          // its trick's rider track (26 + the trick)
  s8 m_3DE; // 26 + a bound on the trick asked for (nothing writes it)
  u8 m_3DF;
  void **m_riderTracks; // the rider's tracks (AnimTrack *s)
  void *m_trickText;    // the trick's points shown (a HudText)
  int m_hits;           // bits waiting (RaceEntryAddHit, RaceEntryTakeHit)
  int m_3EC; // 0x3EC-0x52F: the rider's state (rider.h's RiderState), from its
             // first word
  u8 m_3F0[4];
  int m_poseSet; // m_anim set to a pose once (eased from then on)
  u8 m_3F8[0x102];
  short m_4FA;
  u8 m_4FC[0x34];
  int m_neighbourTime; // when its neighbour last changed
  int m_534;           // func_80022CCC's sign by it (only ever set to 0)
  int m_smoke;         // its smoke
  int m_53C;
  int m_checkpoint;      // its path's point it's at (RaceEntryCheckpoints)
  int m_bestCheckpoint;  // the furthest it reached
  Vector3 m_startPos;    // its start (chunk_38 puts it back there)
  SVECTOR m_startAngles; // and its angles
  RacePath *m_path;      // its path (chunk_31)
  int m_penalties;       // its penalties (each 5 s on its time; chunk_32)
  int m_penaltyOn;       // in a penalty's zone (a penalty on entering it)
};
// A point of a section (0x14 bytes): where the track runs, its direction there
// and its width
struct TrackPathPoint {
  int m_x, m_z; // where it is
  u16 m_angle;  // the track's direction (0x1000 a turn): ahead is (sin, cos)
  short m_halfWidth; // half the track's width there, in 64ths
  short m_0C;        // chunk_31 reads it
  u8 m_0E[2];
  u32 m_cams; // the track cameras (trackcam.h) by lap: bits 15-21 even, 22-28
              // odd (0x3F none)
};
// A section of the track (0x68 bytes; chunk_48's): its points, and the sections
// around it
struct TrackSection {
  short m_id; // its index in the track's sections
  s8 m_02;    // -1: the end of the track
  u8 m_03;
  u32 m_04; // bit 1: counted (chunk_36)
  union {
    int m_pointCount;  // how many points
    u16 m_pointCountH; // the same read as a halfword (chunk_37b's sum of them)
  };
  TrackPathPoint *m_points; // its points
  u8 m_10[0x40];
  struct TrackSection *m_next; // the next section
  struct TrackSection *m_prev; // the previous one
  struct TrackSectionLink {
    struct TrackSectionLink *m_next; // the next
    struct TrackSection *m_section;
  } m_58, m_60; // the sections ahead, behind
};
// A point of a section: where a gate is (4 bytes)
struct TrackPoint {
  short m_pt;  // the point
  short m_sec; // the section
};
// The track's sections (0x118 bytes, the race's 0x1E40; chunk_48's): the
// sections of points the bikes are placed along, and the gates the laps are
// timed at, each a point of a section
struct TrackSections {
  TrackSection *m_sections; // TrackSectionAt's
  u8 m_04[0x40];
  int m_44[16]; // chunk_31 reads them by section
  int m_84[16];
  s8 m_C4[8][4];         // per gate
  TrackPoint m_gates[8]; // 0xE4: the gates (0: the start line)
  u8 m_startGate;        // the gate an entry starts at (chunk_37)
  u8 m_105[3];
  s8 m_lastGate; // 0x108: the last gate
  u8 m_109;
  s8 m_count; // 0x10A: how many sections
  s8 m_10B;   // chunk_31's
  u8 m_10C[0xC];
};
// An entry's time and lap at a gate (8 bytes)
struct RaceSplit {
  int m_time; // the time at the gate
  int m_lap;  // the lap
};
// The race's settings (what its m_10 points at)
struct RaceSettings {
  u8 m_00[0x4D8];
  int m_4D8;
  int m_4DC;
  u8 m_4E0[4];
  int m_4E4;
  int m_4E8;
  int m_4EC[4]; // per stage
  int m_4FC[4];
  int m_50C[4];
  int m_51C[4];
  int m_state; // 0x52C
  int m_530;
  u8 m_534[4]; // a colour (chunk_38 reads its bytes; chunk_65 the word, the
               // screen's)
  int m_538[7];
  int m_554;
  int m_558;
  u8 m_55C[8];
  int m_564[4]; // the time limits, in seconds (chunk_36c)
  char *m_574; // the track's name (chunk_37b), then three more texts (chunk_24)
  char *m_578;
  char *m_57C;
  char *m_580;
};
struct Race {
  int m_00; // flags
  union {
    int m_laps;
    s8 m_lapsB; // its low byte (chunk_34 compares an s8 lap with it)
  };
  int m_08;
  int m_0C;
  RaceSettings *m_10;
  short m_14;     // the laps to run (chunk_37)
  short m_racing; // the entries racing
  int m_18[5];
  int m_byPlace[5];     // the entries by place
  int m_placeOf[5];     // the places by entry
  u32 m_lapTimes[5][8]; // 0x54: each entry's (chunk_24)
  u32 m_F4[5][8];       // the lap times, kept at the race's end (chunk_34)
  int m_194[5];
  RaceSplit m_1A8[5][8]; // each entry's at each gate
  RaceEntry m_entries[5];
  int m_timeLimit; // its time limit, in ms (chunk_36c)
  int m_1DF4;
  u8 m_1DF8[0xC]; // the race's best lap, a Record (gamestate.h): its time
                  // first, or -1
  int m_1E04;
  int m_kind;        // the race's kind (chunk_31)
  int m_replayFlags; // the replay's flags (chunk_38)
  int m_1E10;
  int m_1E14[2];
  int m_1E1C[2];
  s8 m_1E24[2]; // the bikes of mode 1 (chunk_31)
  s8 m_1E26[5]; // of mode 2
  s8 m_1E2B[1]; // of mode 3 (chunk_37 reads more)
  int m_1E2C;   // how many in m_1E24 (chunk_31)
  int m_1E30;   // in m_1E2B
  int m_1E34;   // in m_1E26
  s8 m_1E38;
  s8 m_1E39;
  short m_1E3A;
  struct RecordTable
      *m_record;            // the track's one record (gamestate.h; chunk_31)
  TrackSections m_sections; // 0x1E40
  MotoBase *m_ghostBike;    // chunk_31's object, the ghost's bike (chunk_38)
};
// The race's module (mr3.h)
struct CModuleMr3;
// The track's gates (SDF root 28, 0x188 bytes; docs/formats/sdf.md, "Track
// gates"): its gate lists (the lap's, then the branches), and the race's
// places on it. Its AI entries (kind 0x44) are grouped by their m_group
// (motobase.h), 5 a group. Plain names: no class is known.
struct Track {
  int m_00;
  u8 m_04[0xC];
  int m_linesPerGate; // racing lines per gate list
  int m_startLines;   // lines the bikes are spread over at the start
  u8 m_18[0xC];
  int m_listCount;
  TrackGateList *m_lists; // 0x28: list 0 is the lap
  int m_lapLength;
  u8 m_30[4];
  int m_enabled;     // 0x34
  int m_aiLookAhead; // how far ahead the AI looks for bikes (chunk_41)
  u8 m_3C[0x38];
  RaceEntry *m_ringFirst; // the ring's first (the player)
  int m_78;               // the highest AI group behind the player
  int m_playerPlace;      // 0x7C
  int m_80;
  int m_84;
  int m_88;
  int m_groupCount;       // 0x8C
  int m_groupSize[7];     // 0x90
  MotoAi *m_groups[7][5]; // 0xAC
  // 0x138: the AI's settings, which chunk_41 copies into its globals
  int m_138, m_13C, m_140, m_144, m_148, m_14C, m_150, m_154;
  int m_158, m_15C, m_160, m_164, m_168, m_16C, m_170;
  int m_174[3]; // by gGameDifficulty
  int m_180;
  int m_rivalRange; // how near a rival counts
};

// A gate (0x14 bytes): a point of a gate list
struct TrackGate {
  Vector3 m_pos;
  int m_dist;      // along its list
  short m_heading; // 0x10: (low 12 bits)
  u8 m_room;       // the room to either side (chunk_42)
  u8 m_13;
};

// A racing line's record at a gate (0x20 bytes)
struct TrackLine {
  u8 m_00[6];
  s8 m_lean;   // the lean, in 1/8ths (chunk_42)
  s8 m_offset; // 0x07: across the track, from the gate (x 512)
  u8 m_08[6];
  u8 m_0E; // a value in 2048ths, eased between gates (chunks 41-43)
  u8 m_0F; // bit 7: a stop (chunk_42)
  u8 m_10[0x10];
};

// A gate list (0x14 bytes)
struct TrackGateList {
  int m_count;         // its gates
  TrackGate *m_gates;  // 0x04
  TrackLine **m_lines; // 0x08: its racing lines (null-terminated)
  int m_0C;
  int m_rejoin; // 0x10: the gate of list 0 it rejoins (-1 for list 0)
};

// Its AI entries grouped by their m_group (at the level's start)
void TrackGroupAi(Track *t, CModuleMr3 *w);
int TrackHasGates(Track *t);
// The groups again, and the player's and rivals' state reset
void TrackReset(Track *t, CModuleMr3 *w);
// The race's frame: the ring linked, each racing bike placed, the groups ranked
void TrackUpdate(Track *t, CModuleMr3 *w);
// A bike's gates behind and ahead, its distance and the entries around its
// place
void TrackPlaceBike(Track *t, int i, CModuleMr3 *w, int a);
// The highest AI group among the AI behind an entry (along m_behind)
void TrackGroupBehind(Track *t, RaceEntry *e);
// The racing entries linked into a ring by distance; the one after the biggest
// gap
RaceEntry *TrackLinkRing(Track *t, CModuleMr3 *w);
// Each AI group sorted, furthest first, and ranked
void TrackRankGroups(Track *t);
// The point `to` along the lap from a gate (sec, pt), in a racing line: its
// position and direction, and its gate
void TrackSeek(Track *t, int from, int to, Vector3 *pos, Vector3 *dir, int *sec,
               int *pt, int lane);
// The point between gate pt and the next at frac, offset by the racing line
void TrackLinePos(Track *t, Vector3 *out, int sec, int pt, int lane, int frac,
                  Vector3 *dir);
// chunk_42's globals (the old chunk_41's) (uninitialized, its .sbss in this
// order: docs/data_map.md ".bss")
extern int D_800CB428, D_800CB42C, D_800CB430, D_800CB434, D_800CB438,
    D_800CB43C, D_800CB440;
extern int D_800CB444, D_800CB448, D_800CB44C, D_800CB450, D_800CB454,
    D_800CB458, D_800CB45C;
extern int D_800CB460, D_800CB464, D_800CB468, D_800CB46C, D_800CB470,
    D_800CB474;
// How far b is ahead of a, within half a lap either way
int TrackGap(Track *t, RacePos *a, RacePos *b);
void RacePosInit(RacePos *c);

// An entry's box (m_riderLo, m_riderHi) from its model's eight corners, in the
// frame of its forward and up vectors, padded by pad; out gets that frame
// (chunk_31)
void RaceEntryBox(RaceEntry *b, MATRIX *out, int pad);
// The race's entries and their bikes (chunk_31). An entry's mode (its flags'
// second byte, RaceEntrySetMode; mr3.h's RaceModeName): 0 unused, 1 not
// started, 2 running, 3 arrived, 4 out. RaceSortPlaces puts the entries in
// order, m_byPlace and m_placeOf: those racing by lap and how far along it they
// are (RaceEntryLapProgress), then the ones done, then the others (the callers
// pass a second argument it doesn't read). RaceRankByPoints sorts the entries
// in by their points into m_18, RaceRankOf finds an entry there (or -1)
void RaceResetTimes(Race *r);
int RaceCompareDown(int *a,
                    int *b); // qsort's, the words without their low 3 bits
int RaceCompareUp(int *a, int *b);
int RaceComparePoints(int *a,
                      int *b); // without their low 4 bits, the highest first
void RaceSortPlaces(Race *r, int unused);
void RaceEntryLapProgress(Race *r, RaceEntry *b, TrackSection *s, int d);
struct Mr3RaceArgs;
// Each entry's kind from its seat (gamestate.h's), then its place on the grid
// (m_grid)
void RaceSetupSeats(Race *r, struct Mr3RaceArgs *c);
void RaceSetupSeatBikes(Race *r); // the first seats' bikes, the players'
void RaceKeepPoints(Race *r,
                    int load); // the entries' points to gGamePoints, or back
MotoBase *RaceMakeBike(void *a, const char *name,
                       int kind); // by kind: 2 the AI's, 1 and 3 a human's
void RaceMakeBikes(Race *r);
void RaceFreeBikes(
    Race *r); // the entries' bikes deleted and their shadows freed
int RaceEntryRecord(
    Race *r, int k); // entry k's time or points to the track's record (kind 3)
int RaceTrackKind(
    int track); // the race's kind (m_1E08) for a track (gTrackTypes)
int RaceKindOfType(int type);
void RaceClearRanking(Race *r);
void RaceRankByPoints(Race *r);
int RaceRankOf(Race *r, int k);
void RaceEntrySetMode(RaceEntry *b, int mode);
void RaceEntryClearState(RaceEntry *b);
void RaceEntrySetTeam(RaceEntry *b,
                      int k); // its team (gTeams's), or -1 for none
void RaceEntryUpdateCockpit(RaceEntry *b);
void RaceEntrySetPath(RaceEntry *b, RacePath *p); // its path from the start
// An entry's bike pushed from at by push, other the bike it hit (chunk_38)
void RaceEntryBump(RaceEntry *w, Vector3 *at, Vector3 *push, MotoBase *other);
// An entry's crash and its events (chunk_38, the old chunk_40): its crash's
// frame (dt is passed on to CrashBodyStep), started and ended (the bike put
// back on the track), its waiting bits cleared, set, tested and taken (the
// first, or -1); whether two entries are within w points of each other on the
// track's racing line
void RaceEntryReset(RaceEntry *e);
void RaceEntryCrashStep(RaceEntry *e, int dt);
void RaceEntryCrashStart(RaceEntry *e);
void RaceEntryCrashEnd(RaceEntry *e);
void RaceEntryClearHits(RaceEntry *e);
void RaceEntryAddHit(RaceEntry *e, int b);
int RaceEntryHasHits(RaceEntry *e);
int RaceEntryTakeHit(RaceEntry *e);
int RaceEntryNear(RaceEntry *a, RaceEntry *b, Track *t, int w);
}

static inline RaceEntry *RaceGetEntry(Race *r, int i) {
  return i < 0 ? 0 : &r->m_entries[i];
}

#endif

#ifndef LANGIMG_RACE_H
#define LANGIMG_RACE_H

#include "common.h"
#include "langimg/anim.h"
#include "langimg/crashbody.h"
#include "langimg/matrix.h"
#include "langimg/rider.h"
#include "langimg/shadow.h"
#include "langimg/svector.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vector.h"
#include <libgte.h>

struct TrackGateList;
// A bike (motobase.h): MotoBase, what every entry has, and the AI's, MotoAi
struct MotoBase;
struct MotoAi;
struct CobjetMotoHumain;
struct Cobjet;
struct HudText;

struct CModuleMr3; // the race's module (mr3.h)
struct Track;
// what Unset fills its fields with (a debug fill)
#define RACE_POS_UNSET ((int)0xCDCDCDCD)

// A bike's place on the track, between two of its gates (0x6C bytes, at the
// bike's 0x1B4; RacePos::Unset sets it unknown)
struct RacePos {
  RaceEntry *m_next; // around the ring of racing entries, by distance
  RaceEntry *m_prev;
  RaceEntry *m_lastPrev; // m_prev last frame
  RaceEntry *m_ahead;    // the entry one place ahead, or 0
  RaceEntry *m_behind;   // 0x10: the entry one place behind, or 0
  Vector3 m_n1;          // 0x14: the plane of the point behind (its heading)
  int m_n1Offset;        // 0x20: and its offset (the plane's n.p + offset)
  int m_s1;              // 0x24: how far past it
  int m_frac;            // 0x28: between the two points (4.12)
  Vector3 m_n2;          // 0x2C: the plane of the point ahead
  int m_n2Offset;        // 0x38
  int m_s2;              // 0x3C: how far before it
  int m_sec1, m_pt1;     // 0x40: the point behind's section and index
  int m_sec2, m_pt2;     // 0x48: the point ahead's
  int m_lastDist;        // the last frame's m_dist
  int m_dist;            // 0x54: along the track
  int m_unused58;        // only cleared and copied, never read
  int m_lane;            // 0x5C: the racing line it follows (chunk_43)
  int m_place;           // 0x60: its place in the race (0 first)
  int m_groupRank;       // its place among its AI group
  int m_placed;          // set once its gates are found

  void Unset(); // its gates, planes and section unknown (UNSET)
  // Every field copied from s, one by one (bike.cpp's inline)
  void CopyFrom(RacePos *s);
};

// A point of an entry's path (32 bytes; chunks 31-33): where it goes and its
// times
struct RacePathPoint {
  Vector3 m_pos;
  SVector m_angles;    // the bike's there (chunk_32 puts it back with them)
  u16 m_timeLimits[4]; // chunk_32 reads the time limit from it, by
                       // gGameState.m_difficulty
  int *m_marker; // what shows it (chunk_33 sets and clears bit 1 of its second
                 // word)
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
  int m_pad04; // no use as a field (only its place in the struct)
  union {
    char m_initials[4]; // its riders' records' initials
    int m_initialsWord; // the same, copied as one word
  };
  int m_text;
  int m_riders;
};
extern Team *gTeams;
// The names the menus' "f_team" entries show (another root of the game's file,
// gTeamNames; 12 bytes): by a seat's bike (Seat::m_bike) or a race entry's m_50
// (chunk_24)
struct TeamName {
  char *m_name;
  u8 m_pad04[8];
};
extern TeamName *gTeamNames;
#define TEAM_NAME_COUNT 8 // gTeamNames' entries (CModuleGameMenu::SetListText)

// What the race's m_info points to, and each entry's m_info (chunk_31 copies
// it): only these fields are read. Plain name: what it is isn't known
struct RaceInfo {
  u8 m_pad00[0x100];
  s8 *m_placeOnTrack; // its byte set: an entry is placed on the track
                      // (CModuleMr3::PlaceBike)
  u8 m_pad104[0x10];
  int m_parts[2]; // 0x114: the bikes' parts, by detail
                  // (CModuleMr3::SetObjectLods)
  u8 m_pad11C[0x2D0];
  int m_category; // the race's category: 1-4 the motor's kind 1
                  // (MotoAi::Reset), 5-6 kind 0, where the rider does tricks
                  // (RaceEntry::Animate)
};
// RaceInfo::m_category: the dirt bikes' from 1, the road bikes' these two
// from RACE_CATEGORY_ROAD (MotoAi::Reset); what each one is isn't known
#define RACE_CATEGORY_ROAD 5
#define RACE_CATEGORY_ROAD_COUNT 2

// The rider's parts (gRiderPartIds, the channels Anim::SetAnglesListed sets)
#define RACE_ENTRY_RIDER_PARTS 24
// RiderState::SetNeighbourTurn's turn while a neighbour is near (plus or
// minus, by RaceEntry::m_neighbourTurnPositive)
#define RACE_ENTRY_NEIGHBOUR_TURN 0x320
// The bits of RaceEntry::m_hits TakeHit looks at
#define RACE_ENTRY_HIT_BITS 8

// RaceEntry::m_pointsRun before it's known (racing.cpp sets it then)
#define RACE_ENTRY_POINTS_RUN_UNKNOWN (-0x7FFF)

// The rider's tracks from here on are the tricks' (gTrickMessages)
#define RACE_ENTRY_FIRST_TRICK_TRACK 26
// Its flags (m_flags): bits 1-5 are m_bits.m_kind (Kind), bit 6
// m_bits.m_racing (Racing)
#define RACE_ENTRY_KIND_SHIFT 1
#define RACE_ENTRY_KIND_MASK 0x3E // m_bits.m_kind
#define RACE_ENTRY_RACING_SHIFT 6
#define RACE_ENTRY_FLAG_RACING (1 << RACE_ENTRY_RACING_SHIFT)

struct RaceEntry {
  // Its trick (m_trickState)
  enum {
    TRICK_NONE,
    TRICK_PLAYING,    // its trick's track playing
    TRICK_HALF_POINTS // half its points given (landed early)
  };
  // The rider's tracks the race starts (m_startTrack), by what the race does
  // with them (what each shows isn't known); from RACE_ENTRY_FIRST_TRICK_TRACK
  // on they are the tricks (gTrickMessages)
  enum {
    TRACK_BEATEN_FAR = 23, // a player's entry arrived fifth (never: the test
                           // for third or worse comes first)
    TRACK_BEATEN,          // a player's entry arrived third or worse
    TRACK_WAITING, // a player's entry still on the grid 4 s before the start
                   // (CModuleMr3::StartIdle)
    TRACK_NONE = -1
  };
  // The rider thrown off (m_crashing): falling, then each of its fall's
  // tracks (CrashBody's m_nextTracks) once it's landed
  enum {
    CRASHING_NEXT_TRACKS = -3, // the next ones play
    CRASHING_FIRST_TRACK,      // the first of them plays
    CRASHING_LANDED,           // the tracks are chosen (CrashBody::Step)
    CRASHING_NONE,
    CRASHING_FALLING
  };
  // The chains to solve (m_chains; CModuleMr3::SolveChains): a bit per
  // two-bone chain, by its first channel (which limb each is isn't known)
  enum {
    CHAIN_CHANNEL_11 = 0x1,
    CHAIN_CHANNEL_13 = 0x2,
    CHAIN_CHANNEL_4 = 0x4,
    CHAIN_CHANNEL_6 = 0x8,
    CHAINS_ALL = 0xF // riding
  };
  // Its kind (m_bits.m_kind; a Seat's m_kind too)
  enum {
    KIND_NONE,
    KIND_PLAYER, // a CobjetMotoHumain, a player's
    KIND_AI,     // the AI's
    KIND_GHOST   // a CobjetMotoHumain replaying a run (training with a
                 // shadow, time attack)
  };
  // Its mode (m_flagBytes[1]; RaceEntry::ModeName's names)
  enum {
    MODE_UNUSED,
    MODE_NOT_STARTED,
    MODE_RUNNING,
    MODE_ARRIVED,
    MODE_ELIMINATED
  };
  // Its team (SetTeam's, an index of gTeams): Race::MakeBikes gives each kind's
  // entries the teams from these on, in their order
  enum { TEAM_NONE = -1, TEAM_PLAYER = 0, TEAM_GHOST = 2, TEAM_AI = 4 };
  // m_anim's channels a bike's physics poses (CobjetMotoHumain::PoseParts,
  // MotoAi's)
  enum {
    CHAN_HANDLEBAR = 1,   // turned by the steering
    CHAN_SWINGARM = 21,   // pitched by the back's travel
    CHAN_FORK = 22,       // moved by the front's travel
    CHAN_REAR_WHEEL = 23, // the wheels' turns
    CHAN_FRONT_WHEEL = 24
  };
  // m_crashAsk: a fall of a kind (RaceEntry's step picks CrashBody::FALL_*
  // by it: on the ground or in the air for the wheels', thrown, sliding), or
  // a crash at once (above 0)
  enum {
    CRASH_SLIDE = -4,  // sliding sideways
    CRASH_THROWN,      // thrown off
    CRASH_BACK_WHEEL,  // landed on the back wheel
    CRASH_FRONT_WHEEL, // and on the front
    CRASH_NONE,
    CRASH_STARTED = 2 // the fall started (RaceEntry::Animate clears it after)
  };

  union {
    int m_flags; // & 0x7E: its kind
    struct RaceEntryBits {
      unsigned : 1;
      int m_kind : 5; // 1 and 3: a CobjetMotoHumain (chunk_31), 2: the AI's
      unsigned m_racing : 1; // bit 6: in the race (placed on the track)
      unsigned m_back : 1;   // bit 7: going the wrong way (chunk_36)
    } m_bits;
    u8 m_flagBytes[4];
  };
  u32 m_time;     // its time
  short m_grid;   // its place on the grid (Race::SetupSeats; chunk_42's start
                  // line, CModuleMr3::BikeDraw's colours)
  short m_number; // its number, 0-4 (Race::SetupSeatBikes;
                  // CModuleMr3::BikeDraw's face frames)
  short m_points; // its points
  short m_pointsToAdd; // points still to add to them (chunk_35)
  int m_lapProgress;   // its lap's progress (0x1000000 a lap)
  // m_lapProgress as Race::EntryLapProgress left it, kept while m_lapProgress
  // holds a negative blink code (-1 to -3): the map's marker is drawn there
  // (MapMarker::Draw), -1 none
  int m_lastLapProgress;
  // its progress through the race: m_pointsRun over the race's m_length and
  // m_toLine, in 0x40000ths (Race::EntryLapProgress; Race::SortPlaces sorts by
  // it)
  int m_raceProgress;
  int m_pastLine;                  // how far past the line
  short m_sec, m_pt;               // its section and point
  short m_lastSec, m_lastPt;       // last frame's
  struct BikeControls *m_controls; // its player's controls (controls.h)
  RaceInfo *m_info;                // the race's (Race::m_info; chunk_31)
  MotoBase *m_bike;
  int m_topSpeed; // the highest speed it reached (chunk_35;
                  // RacePanel::SetTopSpeed)
  int m_align;    // its player's screen's texts' alignment (Screen::m_align),
                  // or 0x110 (CModuleMr3::SetPlayerEntry)
  // Its distance from the start line, in points (chunk_36): from the start to
  // the line, and run since (RACE_ENTRY_POINTS_RUN_UNKNOWN before it's known)
  short m_toLine, m_pointsRun;
  s8 m_lap;           // its lap (-1 before the start)
  s8 m_place;         // its place
  s8 m_nextGate;      // the next gate
  s8 m_index;         // its index in the race
  s8 m_playerIndex;   // its player's index (chunk_42)
  s8 m_pastEnd;       // its section is the track's end
                      // (TrackSections::FindPointBehind's)
  char *m_name;       // its name (chunk_24)
  char *m_recordName; // its team's m_initials (chunk_31), the name its
                      // record is made with (chunk_34)
  int m_team; // its slot's (chunk_31's RaceEntry::SetTeam); its team, or -1
              // (chunk_24)
  // Its shadows (shadow.h; chunk_33 makes, moves and draws them): the bike's
  // (with its rider, or alone while the rider is thrown off) and the thrown
  // rider's
  Shadow m_shadows;
  Shadow m_riderShadow;
  Vector3 m_riderLo, m_riderHi; // the thrown rider's box (RaceEntry::Box), its
                                // low and high corners
  Vector3 m_bikeLo, m_bikeHi;   // the bike's alone (its model's channel 0 and
                                // subtrees 1 and 0x15)
  Vector3 m_modelLo, m_modelHi; // its model's first subtree's (bike and rider)
  s8 m_riderShadowOn;           // m_riderShadow placed (read signed)
  s8 m_putBack;    // put back on the track this frame (its pose held)
  u8 m_airFrames;  // frames its bike has been off the ground
  s8 m_crashAsk;   // a crash asked for: > 0 at once, CRASH_* its fall's kind
                   // (chunk_38 starts it)
  s8 m_crashStart; // the crash starts this frame (CobjetMotoHumain::Crash,
                   // MotoAi::Crash)
  s8 m_crashing;   // the rider is thrown off (m_crash): CRASHING_*
  s8 m_crashDone;  // the crash ended: put back on the track next frame
  u8 m_unused18B;  // only cleared (RaceEntry::ClearState), never read
  u8 m_pad18C[4];
  CrashBody m_crash; // 0x190: its rider thrown off (crashbody.h)
  SVector
      m_crashAngles;  // CobjetMotoHumain::Crash's angles, for CrashBody::Start
  Vector3 m_crashPos; // its place when it crashed (chunk_30's camera looks
                      // there)
  int m_crashPosKept; // m_crashPos is kept
  struct Cockpit *m_cockpit; // its cockpit view (cockpit.h)
  // The player's view (CModuleMr3::SetCameraView): the cockpit's (view 1, the
  // bike drawn with it), or view 0, from the rider's eyes (the bike not drawn);
  // kept while it crashes and put back after
  s8 m_cockpitView;
  u8 m_cockpitViewSaved;
  s8 m_eyeView;
  u8 m_eyeViewSaved;
  s8 m_horn;   // sound the horn (set with Traffic::MakeWay; chunk_46 plays it)
  s8 m_hidden; // not drawn, nor its shadows (a track camera's flag 4)
  s8 m_trickState; // TRICK_*
  s8 m_startTrack; // a rider track to start (chunk_38), or -1
  // 0x328: its drawn model (chunk_38's CModuleMr3::BikeDraw draws it; chunk_43
  // writes its channels' angles)
  Anim m_anim;
  AnimTrackPlayer m_player; // 0x360: plays the rider's tracks (chunk_38)
  Pose m_pose;              // 0x3A8: the rider's pose (chunk_08's)
  Pose *m_curPose; // 0x3C4: the pose m_anim is set to (m_pose, or the track's)
  int m_lod[2];    // by player: the detail it was last drawn at (chunk_32)
  u8 m_pad3D0;     // no use as a field (only its place in the struct)
  s8 m_trickSfx;   // the trick's sound played (half-way through it)
  short m_trickPoints; // the trick's points, added to m_pointsToAdd
  u32 m_landTime;      // the last time it was on the ground
  u32 m_trickTime;     // when the trick was asked for (in the air), or 0
  s8 m_chains;         // the chains to solve (CHAIN_*; CModuleMr3::BikeDraw's
               // CModuleMr3::SolveChains): the track's sound byte, or all
  s8 m_trick; // its trick's rider track (RACE_ENTRY_FIRST_TRICK_TRACK + the
              // trick)
  // how many rider tracks it has (the tricks' are from
  // RACE_ENTRY_FIRST_TRICK_TRACK on: a trick asked for must be below it; none,
  // no fall tracks either); nothing writes it by name
  s8 m_riderTrackCount;
  AnimTrack **m_riderTracks; // the rider's tracks
  HudText *m_trickText;      // the trick's points shown
  int m_hits;          // bits waiting (RaceEntry::AddHit, RaceEntry::TakeHit)
  RiderState m_rider;  // 0x3EC: the rider's pose state (rider.h)
  int m_neighbourTime; // when its neighbour last changed
  // RiderState::SetNeighbourTurn's turn is RACE_ENTRY_NEIGHBOUR_TURN when set,
  // else minus it (only ever set to 0)
  int m_neighbourTurnPositive;
  int m_smoke;      // its smoke
  int m_skidWidth;  // its skid marks' width (SkidMarks::Start, Add); only read
  int m_checkpoint; // its path's point it's at (RaceEntry::Checkpoints)
  int m_bestCheckpoint;  // the furthest it reached
  Vector3 m_startPos;    // its start (chunk_38 puts it back there)
  SVector m_startAngles; // and its angles
  RacePath *m_path;      // its path (chunk_31)
  int m_penalties;       // its penalties (each 5 s on its time; chunk_32)
  int m_penaltyOn;       // in a penalty's zone (a penalty on entering it)

  // An entry's box (m_riderLo, m_riderHi) from its model's eight corners, in
  // the frame of its forward and up vectors, padded by pad; out gets that frame
  // (chunk_31)
  void Box(Matrix *out, int pad);
  void SetMode(int mode);
  void ClearState();
  void SetTeam(int team); // its team (gTeams's), or TEAM_NONE
  void UpdateCockpit();
  void SetPath(RacePath *path);   // its path from the start
  void PlaceShadows(MotoBase *d); // both shadows at d's position
  // The rider's joint (its pose's fourth position) turned by in's angles
  // without the lean, then back by all three (rider.cpp's inline)
  inline void PlaceRiderJoint(CobjetMotoHumain *in, Vector3 *a, SVector *s1,
                              SVector *s2, Vector3 *bb, SVector *sv, Matrix *m1,
                              Matrix *m2, Vector3 *cc);
  // An entry's bike pushed from at by push, other the bike it hit (chunk_38)
  void Bump(Vector3 *at, Vector3 *push, MotoBase *other);
  // An entry's crash and its events (chunk_38, the old chunk_40): its crash's
  // frame (dt is passed on to CrashBody::Step), started and ended (the bike put
  // back on the track), its waiting bits cleared, set, tested and taken (the
  // first, or -1); whether two entries are within w points of each other on the
  // track's racing line
  void Reset();
  void CrashStep(CollSurface *surface);
  void CrashStart();
  void CrashEnd();
  void ClearHits();
  void AddHit(int b);
  int HasHits();
  int TakeHit();
  int Near(RaceEntry *b, Track *t, int w);
  void ShowLandingSpeed(int speed);
  // The race's path of checkpoints (an entry's m_path, chunk_32): each frame
  // the entry passes its next point (RaceEntry::PassCheckpoint), its best
  // counted and the point's time given to the race (RaceEntry::ReachCheckpoint,
  // the time left in m_timeLimit); done at the last point. RaceEntry::Respawn
  // puts the bike back at its last point after its time on surface 6;
  // RaceEntry::Penalty adds 5 s once it's x off (x over 0xF00)
  int Checkpoints(CModuleMr3 *o);
  int PathDone();
  void ReachCheckpoint(int n, CModuleMr3 *o);
  int PassCheckpoint(CModuleMr3 *o);
  void Respawn();
  void Penalty(int x);
  // The module's cockpit given to the entry when it's the player's (chunk_31)
  void SetCockpit(CModuleMr3 *module);
  // Its bike's animation each frame from the poses p (the level's bike
  // models' m_poses; chunk_39), and its restart
  void Animate(Pose *p);
  void Restart();
  // Its kind (m_bits.m_kind) shifted out of the word: the bit-field's read
  // schedules otherwise
  int Kind() { return (m_flags << 26) >> 27; }
  // In the race (m_bits.m_racing) shifted out of the word as well
  int Racing() { return ((u32)m_flags >> RACE_ENTRY_RACING_SHIFT) & 1; }
  // The same read as the bit-field, through a local (CModuleMr3::BikeDraw's
  // registers need the inline's copy)
  int KindField() {
    int k = m_bits.m_kind;

    return k;
  }
  // Its bike as the AI's (m_bike is its base)
  MotoAi *AiBike() { return (MotoAi *)m_bike; }
  // And as a rider's (the cameras read it so)
  CobjetMotoHumain *RiderBike() { return (CobjetMotoHumain *)m_bike; }
  // And as the object drawn (its matrix, models, palette and colour)
  Cobjet *BikeObject() { return (Cobjet *)m_bike; }
  // m_crashStart and m_crashing read as one halfword: either set
  int Crashed() { return *(u16 *)&m_crashStart; }
  // A mode's name (raceframe.cpp): "UNUSED", "NOTSTARTED", "RUNNING",
  // "ARRIVED", "ELIMINATED" (0-4)
  static char *ModeName(int mode);
};
// A point of a section (0x14 bytes): where the track runs, its direction there
// and its width
struct TrackPathPoint {
  int m_x, m_z; // where it is
  u16 m_angle;  // the track's direction (0x1000 a turn): ahead is (sin, cos)
  short m_halfWidth; // half the track's width there, in 64ths
  short m_step; // the distance to the next point, in 4ths (Race::SortPlaces:
                // how far past it)
  u32 m_cams;   // the track cameras (trackcam.h) by lap: bits 15-21 even, 22-28
                // odd (0x3F none)

  // Point p's edges, at its half width to either side (f at its angle + 0x400,
  // b the other way); either may be 0
  void Edges(Vector3 *f, Vector3 *b);
  // How far pos is ahead of point p, along its direction
  int Ahead(Vector3 *pos);
  // Point p's direction: (sin, 0, cos) of its angle (4.12)
  void Dir(Vector3 *out);
  // Whether pos lies between points a and b (tracksections.cpp; pos by value
  // first)
  static int Between(Vector3 pos, TrackPathPoint *a, TrackPathPoint *b);
};
// TrackSection::Walk's no point (found, or to stop at)
#define TRACK_SECTION_NO_POINT -1

// A section of the track (0x68 bytes; chunk_48's): its points, and the sections
// around it
// TrackSection::m_flags' bit: its points counted (chunk_36), tested shifted
// down
#define TRACK_SECTION_COUNTED_SHIFT 1

struct TrackSection {
  short m_id;   // its index in the track's sections
  s8 m_segment; // its segment of the lap (TrackSections' m_segStart), -1 none
                // (an entry there has no lap progress: Race::SortPlaces)

  u32 m_flags; // its bit COUNTED_SHIFT
  union {
    int m_pointCount;  // how many points
    u16 m_pointCountH; // the same read as a halfword (chunk_37b's sum of them)
  };
  TrackPathPoint *m_points; // its points
  u8 m_pad10[0x40];
  struct TrackSection *m_next; // the next section
  struct TrackSection *m_prev; // the previous one
  struct TrackSectionLink {
    struct TrackSectionLink *m_next; // the next
    struct TrackSection *m_section;
  } m_ahead, m_behind; // the sections ahead, behind

  TrackPathPoint *Point(int i); // its point i
  TrackPathPoint *First();
  TrackPathPoint *Last();
  // Whether sec is one of the links' sections, from link n on
  int FindLink(TrackSection *sec, TrackSection::TrackSectionLink *n);
  // Whether sec is one of the sections behind s (its m_60)
  int IsBehind(TrackSection *sec);
  // A walk from point pt of section s to the point pos is level with
  // (chunk_46b's comment)
  int Walk(int pt, Vector3 *pos, int *dist, int step, int f,
           TrackPathPoint *end, int hi, int lo);
};
// A point of a section: where a gate is (4 bytes)
struct TrackPoint {
  short m_pt;  // the point
  short m_sec; // the section
};
// The track's sections (0x118 bytes, the race's 0x1E40; chunk_48's): the
// sections of points the bikes are placed along, and the gates the laps are
// timed at, each a point of a section
// The track's gates (TrackSections::m_gates, m_gateInfo; Race::m_splits has
// one per gate)
#define TRACK_MAX_GATES 8

struct TrackSections {
  TrackSection *m_sections; // TrackSections::SectionAt's
  u8 m_pad04[0x40];
  // The lap's segments (a section's m_segment): each one's share of the lap
  // and where it starts (Race::EntryLapProgress; 0x1000000 a lap)
  int m_segSpan[16];
  int m_segStart[16];
  // per gate: the seconds a series race's time limit gains there, by
  // gGameState.m_difficulty, then its split's index (-1 none;
  // CModuleMr3::EntryGateTime)
  s8 m_gateInfo[TRACK_MAX_GATES][4];
  TrackPoint m_gates[TRACK_MAX_GATES]; // 0xE4: the gates (0: the start line)
  u8 m_startGate;                      // the gate an entry starts at (chunk_37)
  u8 m_pad105[3];
  s8 m_lastGate;    // 0x108: the last gate
  u8 m_pad109;      // no use as a field (only its place in the struct)
  s8 m_count;       // 0x10A: how many sections
  s8 m_lineSegment; // the segment of the start section's points before the
                    // line (Race::EntryLapProgress)
  u8 m_pad10C[0xC];

  // Section i of the track (0 for -1 or no sections)
  TrackSection *SectionAt(int i);
  // The point pos is level with, walked to from point *pt of section *sec (step
  // points at a time, x: the sections' bounds, or -1) into the sections after
  // or before when it runs off one end (TrackSections::WalkToNext, dir 1:
  // after); *sec, *pt and *dist updated, 0 when it ends nowhere
  int WalkTo(short *sec, short *pt, Vector3 *pos, int *dist, s8 step, int x,
             int f, TrackPathPoint *end);
  int WalkToNext(short *sec, short *pt, Vector3 *pos, int *dist, int dir,
                 int x);
  // The last point of *pe at or behind x, from *pi on (deep: into the next or
  // previous section); *pr how far x is ahead of it, *pflag set past the end
  // (tracksections.cpp; this only passed on)
  int FindPointBehind(int deep, TrackSection **pe, int *pi, Vector3 *x, int *pr,
                      int *pflag);
};
// An entry's time and lap at a gate (8 bytes)
struct RaceSplit {
  int m_time; // the time at the gate
  int m_lap;  // the lap

  // no time yet, at lap 0
  void Clear() {
    m_time = -1;
    m_lap = 0;
  }
};
// The race's settings (what its m_settings points at)
struct RaceSettings {
  // The track's discipline (m_discipline; a track's type, gTrackTypes, is in
  // the same numbering). 4 is another off-road one, its name unknown
  enum {
    DISCIPLINE_NONE, // no track's (Race::KindOfType's case 0)
    DISCIPLINE_MOTOCROSS,
    DISCIPLINE_SUPERCROSS = 2,
    DISCIPLINE_SPEED = 3,
    DISCIPLINE_TRIAL = 5,
    DISCIPLINE_FREESTYLE = 6,
    DISCIPLINE_DRAGSTER = 7,
    DISCIPLINE_TRAFFIC = 8
  };

  u8 m_pad00[0x4D8];
  // 0x4D8: the time before the line (lap -1) is lap 0's
  // (CModuleMr3::EntryAddTime; the HUD's lap times)
  int m_lapZeroFromStart;
  // lap 0 isn't a best lap (cleared as an entry ends it in race kinds 1 and
  // 2: chunk_34)
  int m_lapZeroNoBest;
  u8 m_pad4E0[4];
  // the run from the grid to the line is lap 0 (the entries start at lap 0,
  // the line ahead; else at lap -1, behind it, and the race is a lap longer:
  // Race::LengthFromLaps); cleared for track 2 in race kind 2
  int m_gridLap;
  int m_modelFarFlagged; // ModelTable::SetZScales' far for meshes of flag 2
  // The views' frustums (Frustum::Setup's a to e), by the screens' layout: the
  // far and near distances, the close distance, the field of view in
  // degrees (also the backdrop's), and the eye's half-width
  int m_viewFar[4];
  int m_viewNear[4];
  int m_viewClose[4];
  int m_viewFov[4];
  int m_discipline; // 0x52C: the database's (DISCIPLINE_*)
  int m_eyeHalfWidth;
  union {
    u8 m_bgColour[4]; // the display's background (chunk_37b reads its bytes)
    u32 m_bgRgb;      // the same as a word, the screen's (chunk_65)
  };
  int m_camMotion[7]; // the cameras' motion (Camera::SetMotion's table entry)
  int m_focal;        // the views' focal length (CModuleMr3::m_focal)
  int m_unused558; // copied to the module's m_unused454 (a Screen's m_unusedF4)
  int m_camPitch;  // 0x55C: the cameras' pitch (CModuleMr3::CameraDefaults)
  u8 m_pad560[4];
  int m_timeLimits[4]; // the time limits, in seconds, by
                       // gGameState.m_difficulty
  char *m_trackName;   // the track's name (chunk_37b), then three more texts
                       // (chunk_24)
  char *m_country;     // the track's country (the results' "PAYS" item)
  char *m_lengthKm;    // its length's text in km ("KLM", by
                       // gGameState.m_settings.m_speedUnits)
  char *m_lengthMiles; // and in miles
};
// A time's highest, 59'59"999 (the times added stop there: raceclock.cpp)
#define RACE_TIME_MAX (SECONDS(60 * 60) - 1)
// The race's players (Race::m_humanEntries, m_topSpeedTime; their entries
// come first), the laps an entry's times are kept for (m_lapTimes) and the
// places on the grid Race::SetupSeats fills
#define RACE_MAX_PLAYERS 2
#define RACE_MAX_LAPS 8
#define RACE_GRID_PLACES 8
// Race::SortPlaces' keys: the lap from bit 29, the progress from bit 3, the
// entry's index in the low bits (CompareDown and CompareUp ignore them);
// RankByPoints': the points from bit 8, the index in the low 4 bits
#define RACE_PLACE_ENTRY_MASK 7
#define RACE_PLACE_PROGRESS_SHIFT 3
#define RACE_PLACE_LAP_SHIFT 29
#define RACE_RANK_ENTRY_MASK 0xF
#define RACE_RANK_POINTS_SHIFT 8
// The race's entries (Race::m_entries) and so its bikes
#define RACE_MAX_ENTRIES 5

// The states (Race::STATE_*): the HUD's layouts are by state (HudLayoutList)
#define RACE_STATE_COUNT 9

struct Race {
  // m_endStatus (the race module's "EndOfRaceStatus" variable)
  enum {
    END_STATUS_ARRIVED = 1, // not all the players' entries are out
    END_STATUS_OUT          // the players' entries all out (MODE_ELIMINATED)
  };
  // The discipline in the game's numbering (m_trackKind; Race::KindOfType maps
  // RaceSettings' to it); speed and dragster pick the cameras' tables
  enum {
    TRACK_NONE, // traffic
    TRACK_MOTOCROSS,
    TRACK_SUPERCROSS,
    TRACK_TRIAL,
    TRACK_FREESTYLE,
    TRACK_SPEED,
    TRACK_DRAGSTER
  };
  // The race's state (m_kind; CModuleMr3::Frame runs the step for it)
  enum {
    STATE_NONE,
    STATE_INTRO,     // before the countdown
    STATE_COUNTDOWN, // CModuleMr3::StartCountdown
    STATE_RACING,
    STATE_REPLAYING,
    STATE_OVER,         // over, no player's entry arrived: CModuleMr3::EndMenu
    STATE_ENTRY_OUT,    // a HUD's state for its entry out
                        // (CModuleMr3::PlayerHudLayout)
    STATE_FINISHED,     // over, a player's entry arrived: EndMenuRanked
    STATE_ENTRY_ARRIVED // the HUD's for its entry arrived
  };

  // The race's mode (m_mode, one bit; Race::PostModules picks it from the game
  // mode and the players), and the sets of them the race tests
  enum {
    MODE_TRAINING = 0x01,        // training, one player alone
    MODE_TRAINING_SHADOW = 0x02, // training against a shadow (or two players')
    MODE_TRIAL = 0x04,
    MODE_TRIAL_2P = 0x08,
    MODE_FREESTYLE = 0x10,
    MODE_FREESTYLE_2P = 0x20,
    MODE_RACE = 0x40, // a race against the AI (single race, quick arcade,
                      // championship, traffic, dragster)
    MODE_RACE_2P = 0x80,
    MODE_TIME_ATTACK = 0x100, // against the track's ghost
    MODES_TRAINING = MODE_TRAINING | MODE_TRAINING_SHADOW,
    MODES_TRIAL = MODE_TRIAL | MODE_TRIAL_2P,
    MODES_FREESTYLE = MODE_FREESTYLE | MODE_FREESTYLE_2P,
    MODES_STUNTS = MODES_TRIAL | MODES_FREESTYLE,
    MODES_ONE_PLAYER = MODE_TRIAL | MODE_FREESTYLE | MODE_RACE,
    MODES_TWO_PLAYERS = MODE_TRIAL_2P | MODE_FREESTYLE_2P | MODE_RACE_2P,
    MODES_GHOST = MODE_TRAINING_SHADOW | MODE_TIME_ATTACK, // a kind 3 entry
    MODES_SOLO = MODES_GHOST | MODE_TRAINING // one player against the clock
  };

  int m_mode; // the race's mode (the level's, docs/formats/sdf.md root 15)
  union {
    int m_laps;
    s8 m_lapsB; // its low byte (chunk_34 compares an s8 lap with it)
  };
  int m_trackKind;  // the discipline in the game's numbering (TRACK_*;
                    // Race::TrackKind's, Mr3RaceArgs::m_kind)
  RaceInfo *m_info; // the bikes' data (the level's; each entry's m_info)
  RaceSettings *m_settings; // the track's settings (the level's)
  // the race's length in points: the lap's sections' points times the laps
  // (one fewer with m_settings' m_gridLap: m_toLine adds that one; chunk_37b)
  short m_length;
  short m_racing;                       // the entries racing
  int m_rankByPoints[RACE_MAX_ENTRIES]; // the entries by points
                                        // (Race::RankByPoints), -1 after
  int m_byPlace[RACE_MAX_ENTRIES];      // the entries by place
  int m_placeOf[RACE_MAX_ENTRIES];      // the places by entry
  u32 m_lapTimes[RACE_MAX_ENTRIES]
                [RACE_MAX_LAPS]; // 0x54: each entry's (chunk_24)
  u32 m_endLapTimes[RACE_MAX_ENTRIES]
                   [RACE_MAX_LAPS]; // the lap times, kept at the
                                    // race's end (chunk_34)
  int m_endTimes[RACE_MAX_ENTRIES]; // the entries' times, kept at the race's
                                    // end (a replay's end puts them back:
                                    // CModuleMr3::RaceOver)
  RaceSplit m_splits[RACE_MAX_ENTRIES]
                    [TRACK_MAX_GATES]; // each entry's at each gate
  RaceEntry m_entries[RACE_MAX_ENTRIES];
  int m_timeLimit;   // its time limit, in ms (chunk_36c)
  int m_clock;       // the race's clock, in ms: from -6000 (the countdown) up
                     // (chunk_34)
  u8 m_bestLap[0xC]; // the race's best lap, a Record (gamestate.h): its time
                     // first, or -1
  int m_endClock;    // m_clock at the race's end (CModuleMr3::RaceOver)
  int m_kind;        // the race's state (STATE_*)
  // m_replayFlags: this frame's of the ghost's run (CModuleMr3::RaceEntryStep)
  enum {
    REPLAY_PATH_RECORDED = 1, // the player's bike's place recorded
    REPLAY_PATH_FULL = 2,     // the recording full, not recorded
    REPLAY_GHOST_PLAYED = 4   // the ghost's bike placed from its recording
  };
  int m_replayFlags; // the replay's flags (REPLAY_*; chunk_38)
  int m_endStatus;   // END_STATUS_* (the race module's "EndOfRaceStatus")
  // by player: when its entry's top speed last rose (gTimer.m_now), -1 none;
  // and when the HUD showed it (500 ms later), -1 not yet (chunk_32)
  int m_topSpeedTime[RACE_MAX_PLAYERS];
  int m_topSpeedShown[RACE_MAX_PLAYERS];
  // The entries by their kind (Race::MakeBikes): the players' (KIND_PLAYER),
  // the AI's and the ghosts' (placed where the player's of the same index is:
  // CModuleMr3::ResetEntry; chunk_37 reads more), and how many of each
  s8 m_humanEntries[RACE_MAX_PLAYERS];
  s8 m_aiEntries[RACE_MAX_ENTRIES];
  s8 m_ghostEntries[1];
  int m_humanCount;
  int m_ghostCount;
  int m_aiCount;
  // AI entries alone keep the race going (CModuleMr3::RacingUpdate); only
  // read, so 0
  s8 m_aiKeepsRacing;
  // The "UpdateTop5" variable's value: 0 without a record table (a demo, or
  // none for the race), 2 with one (CModuleMr3::Start), 1 once an entry's
  // time went into it (CModuleMr3::RaceOver)
  enum { TOP5_NONE, TOP5_UPDATED, TOP5_TABLE };
  s8 m_updateTop5;
  short m_hudRedraw; // set as the race starts: the HUD drawn anew (the module's
                     // m_hudRedraw)
  struct RecordTable
      *m_record;            // the track's one record (gamestate.h; chunk_31)
  TrackSections m_sections; // 0x1E40
  MotoBase *m_ghostBike;    // chunk_31's object, the ghost's bike (chunk_38)

  // The race's entries and their bikes (chunk_31). An entry's mode (its flags'
  // second byte, RaceEntry::SetMode; mr3.h's RaceEntry::ModeName): 0 unused, 1
  // not started, 2 running, 3 arrived, 4 out. Race::SortPlaces puts the entries
  // in order, m_byPlace and m_placeOf: those racing by lap and how far along it
  // they are (Race::EntryLapProgress), then the ones done, then the others (the
  // callers pass a second argument it doesn't read). Race::RankByPoints sorts
  // the entries in by their points into m_18, Race::RankOf finds an entry there
  // (or -1)
  void ResetTimes();
  void SortPlaces(int unused);
  // The best lap's time (m_bestLap's first word), -1 for none
  u32 BestLapTime() { return *(u32 *)m_bestLap; }
  // How many entries are in the race (placed on the track), and how many of
  // them are of a kind (RaceEntry::KIND_*); walked from the last
  int CountRacing() {
    int count = 0;
    RaceEntry *first = m_entries;
    RaceEntry *entry = &m_entries[RACE_MAX_ENTRIES - 1];

    do {
      if (entry->Racing()) {
        count++;
      }
    } while (entry-- != first);
    return count;
  }
  int CountKind(int kind) {
    int count = 0;
    RaceEntry *first = m_entries;
    RaceEntry *entry = &m_entries[RACE_MAX_ENTRIES - 1];

    do {
      if (entry->Racing() && entry->Kind() == kind) {
        count++;
      }
    } while (entry-- != first);
    return count;
  }
  // Entry i, or 0 for i < 0
  RaceEntry *EntryAt(int i) {
    RaceEntry *entry = 0;

    if (i >= 0) {
      entry = &m_entries[i];
    }
    return entry;
  }
  void EntryLapProgress(RaceEntry *entry, TrackSection *section, int fraction);
  // Each entry's kind from its seat (gamestate.h's), then its place on the grid
  // (m_grid)
  void SetupSeats(struct Mr3RaceArgs *args);
  void SetupSeatBikes(); // the first seats' bikes, the players'
  // The entries' points to gGameState.m_points, or back
  void KeepPoints(int load);
  void MakeBikes();
  // An object made, placed and named by kind: 2 the AI's, 1 and 3 a human's
  // (the race unread)
  MotoBase *MakeBike(const char *name, int kind);
  void LengthFromLaps(); // m_length (a lap's points) times the laps run
  void FreeBikes();      // the entries' bikes deleted and their shadows freed
  int EntryRecord(
      int k); // entry k's time or points to the track's record (kind 3)
  void ClearRanking();
  void RankByPoints();
  int RankOf(int index);

  // qsort's (race.cpp), the words without their low 3 bits; without
  // their low 4 bits, the highest first
  static int CompareDown(const void *a, const void *b);
  static int CompareUp(const void *a, const void *b);
  static int ComparePoints(const void *a, const void *b);
  // The race's kind (m_kind) for a track (gTrackTypes), and for a type
  static int TrackKind(int track);
  static int KindOfType(int type);
  // The clamped squared distance of two positions, in 64ths, each axis
  // clamped (racestep.cpp)
  static int DistanceSq(Vector3 *a, Vector3 *b);
  // The race's sounds loaded for the game state's track and bike
  // (racesetup.cpp)
  static void LoadSounds();
  // The race launched (raceslots.cpp, chunk_29): its settings from a save
  // (chunk_37b's), from the menu or for a demo; its game mode by the track
  // (keep: the track kept as the mode's own); its track, bike and laps chosen
  // by the mode; its modules posted (the race's and the game menu's,
  // gMr3ModuleSlots their owner). Start chooses the track and posts them,
  // returning what the last of those returned (read by chunks 27 and 29).
  // Back from a race, the two modules are deleted, then the menu made or the
  // next race started
  static int Start();
  static int SettingsFromMenu();
  // The race's settings put back from a demo's header: 0 without one
  static int SettingsRestore(struct DemoHeader *s);
  static void StartFromMenu(); // the settings from the menu, then Start
  static int StartDemo(int k);
  static void GameModeForTrack(int k, int keep);
  static int ChooseTrack();
  static int PostModules();
};
// The track's gates (SDF root 28, 0x188 bytes; docs/formats/sdf.md, "Track
// gates"): its gate lists (the lap's, then the branches), and the race's
// places on it. Its AI entries (kind 0x44) are grouped by their m_group
// (motobase.h), 5 a group. Track is a placeholder name.
#define TRACK_GROUP_COUNT 7 // the AI's groups, at most (Track::m_groups)

struct Track {
  int m_unused00; // only written (Track::GroupAi clears it), never read
  u8 m_pad04[0xC];
  int m_linesPerGate; // racing lines per gate list
  int m_startLines;   // lines the bikes are spread over at the start
  u8 m_pad18[0xC];
  int m_listCount;
  TrackGateList *m_lists; // 0x28: list 0 is the lap
  int m_lapLength;
  u8 m_pad30[4];
  int m_enabled;     // 0x34
  int m_aiLookAhead; // how far ahead the AI looks for bikes (chunk_41)
  u8 m_pad3C[0x38];
  RaceEntry *m_ringFirst; // the ring's first (the player)
  int m_groupBehind;      // the highest AI group behind the player
  int m_playerPlace;      // 0x7C
  int m_rivalGroup;       // the AI group just ahead the player came within
                          // m_rivalRange of this frame (its first follows its
                          // second closely), -1 none
  int m_lastRivalGroup;   // the last such group, -1 once the player is in it
  int m_finalStretch;     // the player is past 9/10 of the last lap: the AI's
                          // m_behaviour 4
  int m_groupCount;       // 0x8C
  int m_groupSize[TRACK_GROUP_COUNT];                    // 0x90
  MotoAi *m_groups[TRACK_GROUP_COUNT][RACE_MAX_ENTRIES]; // 0xAC
  // 0x138: the AI's settings, which MotoAi::Setup copies into its static
  // members (the s_ ones, of the same names; those marked scaled times
  // m_aiSkill, m_aiBreakGap by 2 less it). Gaps are Track::Gap's, speeds and
  // accelerations MotoAi's
  int m_aiSlowMaxSpeed;   // scaled: drive flag 2's top speed
  int m_aiSlowLineScale;  // scaled: and its lines' speed scale
  int m_aiFollowCapGap;   // following (m_behaviour 2): past this gap no faster
                          // than m_target, within it half speed
  int m_aiFollowSlowGap;  // and past this one flag 2's speeds
  int m_aiCloseStopGap;   // following closely (5): within it stopped
  int m_aiCloseFollowGap; // and up to it close (past it as 3); a slower group
                          // within it is followed closely
  int m_aiBreakGap;       // a group's last breaks away from the player when
                          // its first is this far behind the leader
  int m_aiSlowAccel;      // scaled: flag 2's acceleration (and the slope's cap)
  int m_aiFollowMargin;   // flag 0x20: over m_target's speed
  int m_aiUnused15C;      // copied to MotoAi::s_track15C, never read
  int m_aiNearMax;        // the player's bike nearer than these gaps: not
  int m_aiNearMin;        // m_far (MotoAi::PickLane)
  int m_aiPressMax;  // scaled: the gaps it presses the player within, ahead
  int m_aiPressMin;  // and behind (m_pressure)
  int m_aiUnused170; // scaled into MotoAi::s_track170, never read
  int m_aiSkill[3];  // by gGameState.m_difficulty: the AI's settings' scale
                     // (4.12)
  int m_magic;       // 0x12345678 (Track::GroupAi), never read
  int m_rivalRange;  // how near a rival counts

  // Its AI entries grouped by their m_group (at the level's start)
  void GroupAi(CModuleMr3 *w);
  int HasGates();
  // The groups again, and the player's and rivals' state reset
  void Reset(CModuleMr3 *w);
  // The race's frame: the ring linked, each racing bike placed, the groups
  // ranked
  void Update(CModuleMr3 *w);
  // The highest AI group among the AI behind an entry (along m_behind)
  void GroupBehind(RaceEntry *e);
  // The racing entries linked into a ring by distance; the one after the
  // biggest gap
  RaceEntry *LinkRing(CModuleMr3 *w);
  // Each AI group sorted, furthest first, and ranked
  void RankGroups();
  // The point `to` along the lap from a gate (sec, pt), in a racing line: its
  // position and direction, and its gate
  void Seek(int from, int to, Vector3 *pos, Vector3 *dir, int *sec, int *pt,
            int lane);
  // The point between gate pt and the next at frac, offset by the racing line
  void LinePos(Vector3 *out, int sec, int pt, int lane, int frac, Vector3 *dir);
  // How far b is ahead of a, within half a lap either way
  int Gap(RacePos *a, RacePos *b);
  // A bike's gates behind and ahead, its distance and the entries around its
  // place (again: placed once more after a gate was crossed)
  void PlaceBike(int i, CModuleMr3 *w, int again);
  // The track's walk (track.cpp's inlines)
  void NextPoint(int *s, int *p);
  int InGateSpan(TrackGateList *tab, int s, int p, int to);
  // Track k's picture's file name (raceslots.cpp; Data\Final\<name>.bs, in
  // gTextWork) and its records drawn (or, with a set, its picture shown)
  static char *PictureFileName(int k);
  static void DrawRecords(int a);
};

// A gate (0x14 bytes): a point of a gate list
struct TrackGate {
  Vector3 m_pos;
  int m_dist;      // along its list
  short m_heading; // 0x10: (low 12 bits)
  u8 m_room;       // the room to either side (chunk_42)
  u8 m_roomOther;

  // The plane through it across its heading: its normal into n, its distance
  // returned (track.cpp's)
  inline int Plane(Vector3 *n);
};

// A racing line's record at a gate (0x20 bytes)
struct TrackLine {
  u8 m_pad00[6];
  s8 m_lean;   // the lean, in 1/8ths (chunk_42)
  s8 m_offset; // 0x07: across the track, from the gate (x 512)
  u8 m_pad08[6];
  u8 m_height; // the line's height there, in 2048ths, eased between gates
               // (MotoAi::Slope)
  u8 m_flags;  // bit 7: a stop (chunk_42)
  u8 m_pad10[0x10];
};

// A gate list (0x14 bytes)
struct TrackGateList {
  int m_count;         // its gates
  TrackGate *m_gates;  // 0x04
  TrackLine **m_lines; // 0x08: its racing lines (null-terminated)
  int m_pad0C;         // no use as a field
  int m_rejoin;        // 0x10: the gate of list 0 it rejoins (-1 for list 0)
  // Inlines of motoai.cpp's (LanePoint, NextGate*) and traffic.cpp's
  void LanePoint(int i, int k, Vector3 *out, Vector3 *d);
  void NextGate(int *s, int *pt);
  void NextGateFrom(int *s, int *pt, int q);
  void PointAndDir(int j, Vector3 *v, Vector3 *d, int k);
};

#endif

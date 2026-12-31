#ifndef LANGIMG_CANIM_H
#define LANGIMG_CANIM_H

#include "common.h"
#include "langimg/matrix.h"
#include "langimg/svector.h"
#include "langimg/vector.h"
#include <libgte.h>

struct Model; // mesh.h

// The scene's animations (canim.cpp), what an object's links (Cobjet::m_links)
// index in gCobjetAnims. CanimVertex, CanimSide, CanimMove and CanimMoveCamera
// are the game's names (its class table, chunks 27-28); their base, CanimBase,
// and the keys are placeholders (the base isn't in the table).
//
// An animation steps through a ring of keys: from its key (m_key) to the next
// one (m_nextKey) over m_duration of one of the clocks, m_progress (16.16) of
// the way.

// A key (0x14 bytes): its neighbours in the ring, and the time of
// the step from it
struct CanimKey {
  CanimKey *m_next; // 0x00
  CanimKey *m_prev;
  int m_last;    // 0x08: the last key of the run (1 when made)
  int m_time[2]; // 0x0C: the step's time going forwards and backwards (-1: the
                 // animation's own)

  CanimKey();
};

// CanimMove's key (0x20 bytes): a position and angles
struct CanimMoveKeyBits {
  unsigned m_kind : 8;  // how the step from it goes (CanimMoveKey::KIND_*)
  unsigned m_moves : 2; // its position differs from the one before it
  unsigned m_turns : 2; // and its angles
};
struct CanimMoveKey : CanimKey {
  // m_bits.m_kind
  enum {
    KIND_LINE,     // a straight line
    KIND_CURVE = 1 // a curve through the keys around it
  };

  Vector3 *m_pos; // 0x14
  SVector *m_ang; // 0x18
  union {
    int m_flags; // 0x1C
    CanimMoveKeyBits m_bits;
  };

  CanimMoveKey(); // it moves and turns
};

#define CANIM_POLY_TPAGE_SET 0x40 // m_tpage: its texture page set again

// A polygon of CanimSide (0x24 bytes): what it sets in its model's primitive
struct CanimPoly {
  u8 m_u[4]; // 0x00: its corners' texture coordinates
  u8 m_v[4]; // 0x04
  union {    // 0x08: its corners' colours (the low 24 bits)
    u32 m_rgb[4];
    u8 m_rgbc[4][4];
  };
  s8 m_tpage;        // 0x18: the primitive's 0x12 (or CANIM_POLY_TPAGE_SET)
  short m_clut;      // 0x1A: the primitive's 0x0E
  u32 m_unused1C[2]; // no use as a field (only its place in the struct)
};

// CanimSide's key (0x18 bytes): its polygons
struct CanimSideKey : CanimKey {
  CanimPoly *m_polys; // 0x14

  CanimSideKey();
};

// CanimVertex's key (0x18 bytes): its points
struct CanimVertexKey : CanimKey {
  SVector *m_points; // 0x14

  CanimVertexKey();
};

// CanimBase::m_flags
struct CanimBits {
  int m_dir : 4;   // the keys stepped at a time, and which way (its sign)
  int m_clock : 4; // the clock: CanimBase::CLOCK_*
  unsigned m_hold
      : 4; // set (Seq::TurnLinks): Cobjet::ApplyAnim leaves it alone
  unsigned m_snap : 4; // started snapped: Cobjet::ApplyAnim takes it as moved,
                       // without its update, and clears it
  unsigned m_unused16 : 16; // cleared by the constructor, never read
};

#define CANIM_BASE_CLOCK_COUNT 3 // the clocks (CanimBase::CLOCK_*)
// m_flags' view of m_bits.m_dir: its bits, and its sign's (the key's
// m_time going backwards)
#define CANIM_BASE_DIR_MASK 0xF
#define CANIM_BASE_DIR_SIGN_SHIFT 3
// m_flags' views of m_bits.m_hold and m_snap
#define CANIM_BASE_HOLD_MASK 0xF00
#define CANIM_BASE_SNAP_MASK 0xF000
// m_progress through the step, 16.16: 1.0 at its end
#define CANIM_BASE_PROGRESS_SHIFT 16
#define CANIM_BASE_PROGRESS_END (1 << CANIM_BASE_PROGRESS_SHIFT)
// CanimBase::m_bits.m_hold's place in m_flags
#define CANIM_BASE_HOLD_SHIFT 8

class CanimBase {
public:
  // m_id: its kind (KIND_MOVE to KIND_MOVE_UNUSED all CanimMove's,
  // Cobjet::ApplyAnim; no CanimMove of this game sets 3 or 5)
  enum {
    KIND_ANY = -1,    // Cobjet::StopAnims, RestartAnims: of every kind
    KIND_SIDE = 1,    // CanimSide
    KIND_VERTEX,      // CanimVertex
    KIND_MOVE,        // CanimMove
    KIND_MOVE_CAMERA, // CanimMoveCamera
    KIND_MOVE_UNUSED  // a third CanimMove kind, none made in this game
  };
  // m_play: at a key, whether it goes on
  enum {
    PLAY_NEVER,
    PLAY_RUN,   // to the end of the run (when made)
    PLAY_ALWAYS // around the ring again
  };
  // m_order: which key is next
  enum {
    ORDER_NEXT = 1, // the next by m_dir (when made)
    ORDER_BOUNCE,   // back and forth
    ORDER_RANDOM    // a random step either way
  };
  // m_bits.m_clock: the clock it runs on
  enum {
    CLOCK_NOW, // the real time (gTimer.m_now)
    CLOCK_RUN, // the module's run time
    CLOCK_GAME // the game's (the race's)
  };

  // The clocks, set each frame (CanimBase::UpdateClocks,
  // CanimBase::UpdateGameClock), and their steps, by CLOCK_*: canim.cpp's
  // .sbss, the steps then the clocks (each array of 12 bytes on 8: the word
  // after the steps is the alignment's). GCC writes a class's static members in
  // the reverse of the order the class declares them.
  static int s_clockTimes[CANIM_BASE_CLOCK_COUNT];
  static int s_clockSteps[CANIM_BASE_CLOCK_COUNT];

  int m_id;    // 0x00: its kind (KIND_*)
  int m_play;  // 0x04: PLAY_*
  int m_order; // 0x08: ORDER_*
  union {
    int m_flags; // 0x0C
    CanimBits m_bits;
  };
  int m_progress;      // 0x10: of the step (16.16)
  int m_duration;      // 0x14: the step's
  int m_lastTime;      // 0x18: when it was last updated
  int *m_unusedArray;  // 0x1C: an array, only cleared and deleted
  CanimKey *m_keys;    // 0x20: the ring of keys
  int m_startTime;     // 0x24: the step's
  CanimKey *m_key;     // 0x28: the step's first key
  CanimKey *m_nextKey; // 0x2C: and its last (0: stopped)
  CanimKey *m_endKey;  // 0x30: the key it stopped on, the frame it did
  // vtable pointer at 0x34

  CanimBase();
  // Its keys and m_unusedArray deleted
  virtual ~CanimBase();
  // A key of its kind, made
  virtual CanimKey *NewKey();
  // Stepped to the clock's time; 1 if it moved
  virtual int Update();
  // At its key at once
  virtual void ApplyKey();
  // Its state kept as the step's start
  virtual void KeepState();
  // The step from its key started: its time (unless the key has one), its
  // direction (0: as it was), snapped to the key or not, and how far into it
  // (-1: not)
  virtual void Start(int duration, int dir, int snap, int late);
  // Its key set count keys into the run (going backwards, from the run's last
  // key), then stepped on while *time covers each step's time (*time less what
  // they took)
  void Seek(int dir, int *time, int count);
  // The key after its key, by its order and direction
  CanimKey *NextKey();
  // The animations' clocks stepped (canim.cpp): the real time's (the module
  // runner's frame) and the game's (the race's frame)
  static void UpdateClocks();
  static void UpdateGameClock();
};

// CanimMovePath::m_flags and CanimMove::m_turnFlags
struct CanimMoveBits {
  int m_facePath : 8; // set: its angles are its path's, not its keys'
  int m_matSet : 4;   // its matrix was set (m_facePath)
  int m_moved : 4;    // its position changed
  int m_unused16 : 16;
};
struct CanimTurnBits {
  unsigned m_turned : 24; // its angles changed
  unsigned m_unused24 : 8;
};

// m_flags' views of m_bits.m_matSet and m_moved: their bits, and 1 in them
#define CANIM_MOVE_PATH_MAT_SET_MASK 0xF00
#define CANIM_MOVE_PATH_MAT_SET 0x100
#define CANIM_MOVE_PATH_MOVED_MASK 0xF000
#define CANIM_MOVE_PATH_MOVED 0x1000

// How a move goes along its path (CanimMove::m_path), cleared when made: the
// one field of CanimMove built by a constructor (CanimMove has GCC's own,
// inlined where one is made, and no copy of it written out)
struct CanimMovePath {
  union {
    s8 m_facePath;
    int m_flags;
    CanimMoveBits m_bits;
  };

  CanimMovePath() { m_facePath = 0; }
};

// m_turnFlags' view of m_turnBits.m_turned
#define CANIM_MOVE_TURNED_MASK 0xFFFFFF

// An object's position and angles moved along keys (0x9C bytes): what it drives
// is gCobjetAnimated
class CanimMove : public CanimBase {
public:
  Vector3 m_dir;        // 0x38: the way it last moved (m_facePath)
  Vector3 m_pos;        // 0x44: its position
  Vector3 m_lastPos;    // 0x50: at the step's start
  Vector3 m_tan0;       // 0x5C: the curve's tangents at the step's two ends
  Vector3 m_tan1;       // 0x68
  SVector m_ang;        // 0x74: its angles
  SVector m_lastAng;    // 0x7C: at the step's start
  SVector m_angTan0;    // 0x84: their tangents at the step's two ends
  SVector m_angTan1;    // 0x8C
  CanimMovePath m_path; // 0x94
  union {
    int m_turnFlags; // 0x98
    CanimTurnBits m_turnBits;
  };

  virtual ~CanimMove();
  virtual CanimKey *NewKey();
  virtual int Update();
  virtual void ApplyKey();
  virtual void KeepState();
  virtual void Start(int duration, int dir, int snap, int late);
  // Its matrix looking along the way from one point to the other (or the way
  // it last moved)
  void FacePath(Matrix *out, Vector3 *from, Vector3 *to);
  // Its position and angles m_progress of the way to to and toAng: in a line,
  // or along the curve from p0 and a0 to p1 and a1 (the key to's)
  void Line(Vector3 *to, SVector *toAng);
  void Curve(Vector3 *p0, Vector3 *p1, SVector *a0, SVector *a1,
             CanimMoveKey *to);
  // The curve's tangents at the step's ends, of its positions and of its
  // angles
  void Tangents();
  void AngleTangents();
  // An angle brought within half a turn of target
  static void AngleNear(short *angle, short target);
};

// A camera's move (0xA0 bytes): its target too
class CanimMoveCamera : public CanimMove {
public:
  int m_target; // 0x9C: copied into the camera's
                // (CobjetCameraMotion::m_target), -1: none

  CanimMoveCamera(); // no target
  // Its target given to the camera it drives, then CanimMove's
  virtual int Update();
};

// A model's polygons' colours and texture coordinates moved along keys (0x48
// bytes)
class CanimSide : public CanimBase {
public:
  int m_model;        // 0x38: its index in gModels (-1: none)
  int m_count;        // 0x3C: its polygons
  int *m_prims;       // 0x40: their primitives' indices in the model
  CanimPoly *m_polys; // 0x44: their state at the step's start

  CanimSide();
  virtual ~CanimSide();
  virtual CanimKey *NewKey();
  virtual int Update();
  virtual void ApplyKey();
  virtual void KeepState();
  virtual void Start(int duration, int dir, int snap, int late);
  // Its model's primitives (of gModels) given the key's polygons, or the
  // polygons m_progress of the way from its state to the key's
  int SetPrims(CanimSideKey *key, Model *model);
  int BlendPrims(CanimSideKey *key, Model *model);
};

// A model's points moved along keys (0x4C bytes)
class CanimVertex : public CanimBase {
public:
  int m_model;       // 0x38: its index in gModels (-1: none)
  int m_count;       // 0x3C: its points
  int *m_points;     // 0x40: their indices in the model
  SVector *m_start;  // 0x44: their state at the step's start
  SVector *m_offset; // 0x48: what each model point is moved by, by its index

  CanimVertex();
  void Clear(); // its own fields cleared
  virtual ~CanimVertex();
  virtual CanimKey *NewKey();
  virtual int Update();
  virtual void ApplyKey();
  virtual void KeepState();
  virtual void Start(int duration, int dir, int snap, int late);
};

// An animation's vtable, as the class tables take it from a made one (the
// level's animations are made with it; modulemenu.cpp sets CanimMove's): GCC's
// hidden pointer, the word after CanimBase's data. Not a member: CanimBase's
// inline members are written out in its key function's file (canim.cpp)
inline void *&VtableOf(CanimBase *o) { return *(void **)(&o->m_endKey + 1); }

// What gCobjetAnims points to
struct CanimTable {
  CanimBase **m_items;
};

#endif

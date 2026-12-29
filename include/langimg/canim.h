#ifndef LANGIMG_CANIM_H
#define LANGIMG_CANIM_H

#include "common.h"
#include "langimg/vector.h"
#include "psyq.h"

// The vtables are data tables in canim.cpp (vtable.h), not GCC's
// (docs/decomp.md, "Vtables")
#pragma interface

// The scene's animations (canim.cpp), what an object's links (Cobjet::m_links)
// index in gCobjetAnims. CanimVertex, CanimSide, CanimMove and CanimMoveCamera
// are the game's names (its class table, chunks 27-28); their base, CanimBase,
// and the keys are placeholders (the base isn't in the table).
//
// An animation steps through a ring of keys: from its key (m_key) to the next
// one (m_nextKey) over m_duration of one of the clocks, m_progress (16.16) of
// the way.

// A key (0x14 bytes, CanimKeyInit): its neighbours in the ring, and the time of
// the step from it
struct CanimKey {
  CanimKey *m_next; // 0x00
  CanimKey *m_prev;
  int m_last;    // 0x08: the last key of the run (1 when made)
  int m_time[2]; // 0x0C: the step's time going forwards and backwards (-1: the
                 // animation's own)
};

// CanimMove's key (0x20 bytes): a position and angles
struct CanimMoveKeyBits {
  unsigned m_kind : 8;  // 1: the step from it is a curve
  unsigned m_moves : 2; // its position differs from the one before it
  unsigned m_turns : 2; // and its angles
};
struct CanimMoveKey : CanimKey {
  Vector3 *m_pos; // 0x14
  SVECTOR *m_ang; // 0x18
  union {
    int m_flags; // 0x1C
    CanimMoveKeyBits m_bits;
  };
};

// A polygon of CanimSide (0x24 bytes): what it sets in its model's primitive
struct CanimPoly {
  u8 m_u[4]; // 0x00: its corners' texture coordinates
  u8 m_v[4]; // 0x04
  union {    // 0x08: its corners' colours (the low 24 bits)
    u32 m_rgb[4];
    u8 m_rgbc[4][4];
  };
  s8 m_tpage;   // 0x18: the primitive's 0x12 (0x40: its texture page set again)
  u8 m_19;      // no use as a field (only its place in the struct)
  short m_clut; // 0x1A: the primitive's 0x0E
  u32 m_1C[2];  // no use as a field (only its place in the struct)
};

// CanimSide's key (0x18 bytes, CanimSideKeyInit): its polygons
struct CanimSideKey : CanimKey {
  CanimPoly *m_polys; // 0x14
};

// CanimVertex's key (0x18 bytes, CanimVertexKeyInit): its points
struct CanimVertexKey : CanimKey {
  SVECTOR *m_points; // 0x14
};

// CanimBase::m_flags
struct CanimBits {
  int m_dir : 4;   // the keys stepped at a time, and which way (its sign)
  int m_clock : 4; // the clock: gCanimTimeNow, gCanimTimeRun or gCanimTimeGame
  unsigned m_hold : 4; // set (SeqTurnLinks): Cobjet::ApplyAnim leaves it alone
  unsigned m_snap : 4; // started snapped: Cobjet::ApplyAnim takes it as moved,
                       // without its update, and clears it
  unsigned m_16 : 16;
};

class CanimBase {
public:
  int m_id;   // 0x00: its kind: 1 CanimSide, 2 CanimVertex, 3-5 CanimMove's (4
              // CanimMoveCamera)
  int m_play; // 0x04: at a key, it goes on: 0 never, 1 to the end of the run (1
              // when made), 2 always
  int m_order; // 0x08: the next key: 1 the next by m_dir, 2 back and forth, 3
               // at random
  union {
    int m_flags; // 0x0C
    CanimBits m_bits;
  };
  int m_progress;      // 0x10: of the step (16.16)
  int m_duration;      // 0x14: the step's
  int m_lastTime;      // 0x18: when it was last updated
  int *m_1C;           // 0x1C: an array, deleted with it
  CanimKey *m_keys;    // 0x20: the ring of keys
  int m_startTime;     // 0x24: the step's
  CanimKey *m_key;     // 0x28: the step's first key
  CanimKey *m_nextKey; // 0x2C: and its last (0: stopped)
  CanimKey *m_endKey;  // 0x30: the key it stopped on, the frame it did
  // vtable pointer at 0x34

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
};

// CanimMove::m_moveFlags and m_turnFlags
struct CanimMoveBits {
  int m_facePath : 8; // set: its angles are its path's, not its keys'
  int m_matSet : 4;   // its matrix was set (m_facePath)
  int m_moved : 4;    // its position changed
  int m_hi : 16;
};
struct CanimTurnBits {
  unsigned m_turned : 24; // its angles changed
  unsigned m_hi : 8;
};

// An object's position and angles moved along keys (0x9C bytes): what it drives
// is gCobjetAnimated
class CanimMove : public CanimBase {
public:
  Vector3 m_dir;     // 0x38: the way it last moved (m_facePath)
  Vector3 m_pos;     // 0x44: its position
  Vector3 m_lastPos; // 0x50: at the step's start
  Vector3 m_tan0;    // 0x5C: the curve's tangents at the step's two ends
  Vector3 m_tan1;    // 0x68
  SVECTOR m_ang;     // 0x74: its angles
  SVECTOR m_lastAng; // 0x7C: at the step's start
  SVECTOR m_angTan0; // 0x84: their tangents at the step's two ends
  SVECTOR m_angTan1; // 0x8C
  union {
    s8 m_facePath; // 0x94
    int m_moveFlags;
    CanimMoveBits m_moveBits;
  };
  union {
    int m_turnFlags; // 0x98
    CanimTurnBits m_turnBits;
  };
};

// A camera's move (0xA0 bytes): its target too
class CanimMoveCamera : public CanimMove {
public:
  int m_target; // 0x9C: copied into the camera's
                // (CobjetCameraMotion::m_target), -1: none
};

// A model's polygons' colours and texture coordinates moved along keys (0x48
// bytes)
class CanimSide : public CanimBase {
public:
  int m_model;        // 0x38: its index in gModels (-1: none)
  int m_count;        // 0x3C: its polygons
  int *m_prims;       // 0x40: their primitives' indices in the model
  CanimPoly *m_polys; // 0x44: their state at the step's start
};

// A model's points moved along keys (0x4C bytes)
class CanimVertex : public CanimBase {
public:
  int m_model;       // 0x38: its index in gModels (-1: none)
  int m_count;       // 0x3C: its points
  int *m_points;     // 0x40: their indices in the model
  SVECTOR *m_start;  // 0x44: their state at the step's start
  SVECTOR *m_offset; // 0x48: what each model point is moved by, by its index
};

// What gCobjetAnims points to
struct CanimTable {
  CanimBase **m_items;
};

// The vtable pointer (at 0x34), set by the constructors and destructors, which
// are plain functions here
#define CANIM_VTABLE(o) (*(int **)((char *)(o) + 0x34))

extern "C" {
// The clocks an animation runs on (CanimBits::m_clock), set each frame, and
// their steps. In this order, the order canim.cpp defines them in (its .sbss
// follows the declarations); nothing reads D_800CB87C.
extern int gCanimStepNow, gCanimStepRun, gCanimStepGame, D_800CB87C;
extern int gCanimTimeNow, gCanimTimeRun, gCanimTimeGame;
void CanimClocksUpdate(void);    // the real time's (the module runner's frame)
void CanimGameClockUpdate(void); // the game's (the race's frame)

// The keys' constructors
CanimKey *CanimKeyInit(CanimKey *k);
CanimMoveKey *CanimMoveKeyInit(CanimMoveKey *k);
CanimSideKey *CanimSideKeyInit(CanimSideKey *k);
CanimVertexKey *CanimVertexKeyInit(CanimVertexKey *k);

// CanimBase: its constructor and destructor (its keys and m_1C deleted), and
// its methods. The vtables are declared as ints and their addresses taken: as
// arrays, GCC 2.91 schedules CanimMoveCameraInit's second address before its
// return address's load
extern int gCanimBaseVtable;
CanimBase *CanimBaseInit(CanimBase *o);
void CanimBaseDelete(CanimBase *o, int flags);
CanimKey *CanimBaseNewKey(void); // none
int CanimBaseUpdate(CanimBase *o);
void CanimBaseApplyKey(void);  // empty
void CanimBaseKeepState(void); // empty
void CanimBaseStart(CanimBase *o, int duration, int dir, int snap, int late);
// Its key set n keys into the run (going backwards, from the run's last key),
// then stepped on while *t covers each step's time (*t less what they took)
void CanimSeek(CanimBase *o, int dir, int *t, int n);
// The key after its key, by its order and direction
CanimKey *CanimNextKey(CanimBase *o);

// CanimMove's (its constructor is inlined: CanimBaseInit, its vtable,
// m_facePath 0)
extern int gCanimMoveVtable __asm__("_vt.9CanimMove");
void CanimMoveDelete(CanimMove *o, int flags) __asm__("_._9CanimMove");
CanimMoveKey *CanimMoveNewKey(void);
int CanimMoveUpdate(CanimMove *o);
void CanimMoveApplyKey(CanimMove *o);
void CanimMoveKeepState(CanimMove *o);
void CanimMoveStart(CanimMove *o, int duration, int dir, int snap, int late);
// Its matrix looking along the way from a to b (or the way it last moved)
void CanimMoveFacePath(CanimMove *o, MATRIX *out, Vector3 *a, Vector3 *b);
// Its position and angles m_progress of the way to p and a: in a line, or along
// the curve from p0 and a0 (the key k's)
void CanimMoveLine(CanimMove *o, Vector3 *p, SVECTOR *a);
void CanimMoveCurve(CanimMove *o, Vector3 *p0, Vector3 *p1, SVECTOR *a0,
                    SVECTOR *a1, CanimMoveKey *k);
// The curve's tangents at the step's ends, of its positions and of its angles
void CanimMoveTangents(CanimMove *o);
void CanimMoveAngleTangents(CanimMove *o);
// An angle brought within half a turn of b (in 4096ths)
void CanimAngleNear(short *a, short b);

// CanimMoveCamera's
extern int gCanimMoveCameraVtable __asm__("_vt.15CanimMoveCamera");
CanimMoveCamera *
CanimMoveCameraInit(CanimMoveCamera *o) __asm__("__15CanimMoveCamera");
void CanimMoveCameraDelete(CanimMoveCamera *o,
                           int flags) __asm__("_._15CanimMoveCamera");
int CanimMoveCameraUpdate(CanimMoveCamera *o);

// CanimSide's
extern int gCanimSideVtable __asm__("_vt.9CanimSide");
CanimSide *CanimSideInit(CanimSide *o) __asm__("__9CanimSide");
void CanimSideDelete(CanimSide *o, int flags) __asm__("_._9CanimSide");
CanimSideKey *CanimSideNewKey(void);
int CanimSideUpdate(CanimSide *o);
void CanimSideApplyKey(CanimSide *o);
void CanimSideKeepState(CanimSide *o);
void CanimSideStart(CanimSide *o, int duration, int dir, int snap, int late);
// Its model's primitives (m: its model, of gModels) given the key k's polygons,
// or the polygons m_progress of the way from its state to the key's
int CanimSideSetPrims(CanimSide *o, CanimSideKey *k, int *m);
int CanimSideBlendPrims(CanimSide *o, CanimSideKey *k, int *m);

// CanimVertex's (CanimVertexClear: its own fields cleared)
extern int gCanimVertexVtable __asm__("_vt.11CanimVertex");
CanimVertex *CanimVertexInit(CanimVertex *o) __asm__("__11CanimVertex");
void CanimVertexClear(CanimVertex *o);
void CanimVertexDelete(CanimVertex *o, int flags) __asm__("_._11CanimVertex");
CanimVertexKey *CanimVertexNewKey(void);
int CanimVertexUpdate(CanimVertex *o);
void CanimVertexApplyKey(CanimVertex *o);
void CanimVertexKeepState(CanimVertex *o);
void CanimVertexStart(CanimVertex *o, int duration, int dir, int snap,
                      int late);
}

#endif

#ifndef LANGIMG_SKIDMARK_H
#define LANGIMG_SKIDMARK_H

// The skid marks (chunk_07): a pool of nodes, each a stretch of a wheel's mark
// across the ground (its two ends placed by the wheel's matrix), linked into
// up to 200 marks. chunk_35 starts a mark when a bike brakes hard and adds to
// it while it does, through a handle (the node's index << 16 | the mark's);
// the oldest node and mark are reused. Each frame the marks the camera sees
// are drawn. The pool is the level's one, Singleton<SkidMarks>::Get(): an SDF
// variable of the level (raceslots.cpp binds it) given its memory by
// racesetup.cpp. SkidMarks is a placeholder name.

#include "common.h"
#include "langimg/matrix.h"
#include "langimg/singleton.h"
#include "langimg/vector.h"

#define SKID_NONE -32000          // a node's link, a mark's first: none
#define SKID_NODE_NO_MARK -1      // a node's mark: none (out of every mark)
#define SKID_MARKS_MAX_NODES 1600 // SkidMarks::Alloc's most
// A handle (SkidMarks::Start's and Add's): the node's index above the mark's,
// or SKID_MARKS_NO_HANDLE (racestep.cpp's m_smoke when no mark is going on)
#define SKID_MARKS_NO_HANDLE -1
#define SKID_MARKS_HANDLE_NODE_SHIFT 16
#define SKID_MARKS_HANDLE_MARK_MASK 0xFFFF
#define SKID_MARKS_MAX_QUADS 200 // SkidMarks::DrawSeen's most a frame
// The marks' sprite's semi-transparency: the tpage's rate 2 (the background
// minus the mark, so they darken the ground), in the sprite's second word
// (the tpage its high half, the rate at its GPU_DRAW_RATE_SHIFT)
#define SKID_MARKS_SUBTRACT 0x400000

// A node (0x38 bytes): linked to others by their distance in the array. Each
// of its fields is the last two bytes of an 8-byte run: the six before each
// are never read or written (m_unused*)
struct SkidNode {
  u8 m_unused00[6];
  short m_x; // its position, in 1/32
  u8 m_unused08[6];
  short m_y;
  u8 m_unused10[6];
  short m_z;
  u8 m_unused18[6];
  u8 m_dirX; // its direction's x and z (signed)
  u8 m_dirZ;
  u8 m_unused20[6];
  short m_next; // 0x26: to the next, or SKID_NONE
  u8 m_unused28[6];
  short m_prev; // 0x2E: to the previous, or SKID_NONE
  u8 m_unused30[6];
  short m_mark; // 0x36: its mark, or SKID_NODE_NO_MARK

  // A node: unlinked, its next (or 0), linked after the node d away, and
  // unlinked from its previous (its mark if it was the mark's first, else
  // SKID_NODE_NO_MARK)
  // or its next (that next)
  void Init();
  SkidNode *Next();
  void Link(int offset);
  int UnlinkPrev();
  SkidNode *UnlinkNext();
};

// A mark's base: a point in 4096ths of the world's units (>> 12)
struct SkidBase {
  short x, y, z;

  inline void ToVector(Vector3 *out); // particle.cpp's
};

// A mark (0x18 bytes): its position, its size and its newest node
struct SkidMark {
  Vector3 m_pos;
  int m_size;      // its size
  SkidBase m_base; // its newest node's left end, >> 12: the nodes' offsets'
                   // origin (SkidMarks::Place, DrawSeen)
  short m_first;

  // A mark: emptied, and its first node taken (SKID_NONE: none)
  void Init();
  int TakeFirst();
};

#define SKID_MARKS_MARK_COUNT 200 // m_marks' size

// The pool: its nodes and marks, and the next of each to be (re)used
struct SkidMarks {
  SkidNode *m_nodes;
  SkidMark m_marks[SKID_MARKS_MARK_COUNT];
  short m_unused12C4; // no use as a field (only its place in the struct)
  short m_count;
  short m_nextNode;
  short m_nextMark;

  // The pool: emptied; given its memory (as many nodes as fit,
  // SKID_MARKS_MAX_NODES at most; what's left returned); a mark freed, a node
  // taken out, a node's two ends placed by the matrix (its mark's box grown to
  // them), the next node
  void Reset();
  int Alloc(SkidNode *mem, u32 size);
  void FreeMark(int slot);
  void FreeNode(int node);
  void Advance();
  void Place(Matrix *matrix, Vector3 *pos, int width, int slot);
  // A mark started at pos (matrix is the wheel's), and a node added to a
  // handle's: the new handle (SKID_MARKS_NO_HANDLE when the handle's node was
  // reused)
  int Start(Matrix *matrix, Vector3 *pos, int width);
  int Add(int handle, Matrix *matrix, Vector3 *pos, int width);
  // Drawn: the marks seen (a sphere around each, in front of the camera and
  // within the frustum) flagged in the scratchpad, then drawn
  void Draw();
  void Cull(u8 *seen);
  void DrawSeen(u8 *seen);

private:
  friend struct RaceSlots;
  friend struct Singleton<SkidMarks>;
  // The level's pool (an SDF variable of the level, bound by RaceSlots::Load)
  static SkidMarks *s_instance;
};

#endif

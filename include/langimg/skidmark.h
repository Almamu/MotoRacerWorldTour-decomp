#ifndef LANGIMG_SKIDMARK_H
#define LANGIMG_SKIDMARK_H

// The skid marks (chunk_07): a pool of nodes, each a stretch of a wheel's mark
// across the ground (its two ends placed by the wheel's matrix), linked into
// up to 200 marks. chunk_35 starts a mark when a bike brakes hard and adds to
// it while it does, through a handle (the node's index << 16 | the mark's);
// the oldest node and mark are reused. Each frame the marks the camera sees
// are drawn. The pool is gSkidMarks, an SDF variable of the level (chunk_28)
// given its memory by chunk_37. Plain names: no class is known.

#include "common.h"
#include "langimg/vector.h"
#include "psyq.h"

#ifdef __cplusplus
extern "C" {
#endif
#define SKID_NONE -32000

// A node (0x38 bytes): linked to others by their distance in the array
struct SkidNode {
  u8 m_00[6];
  short m_x; // its position, in 1/32
  u8 m_08[6];
  short m_y;
  u8 m_10[6];
  short m_z;
  u8 m_18[6];
  u8 m_dirX; // its direction's x and z (signed)
  u8 m_dirZ;
  u8 m_20[6];
  short m_next; // 0x26: to the next, or SKID_NONE
  u8 m_28[6];
  short m_prev; // 0x2E: to the previous, or SKID_NONE
  u8 m_30[6];
  short m_mark; // 0x36: its mark, or -1
};

// Three angles
struct SkidAngles {
  short x, y, z;
};

// A mark (0x18 bytes): its position, its size and its newest node
struct SkidMark {
  Vector3 m_pos;
  int m_size;                // its size
  SkidAngles m_normalAngles; // its ground's normal, as angles
  short m_first;
};

// The pool: its nodes and marks, and the next of each to be (re)used
struct SkidMarks {
  SkidNode *m_nodes;
  SkidMark m_marks[200];
  short m_12C4; // no use as a field (only its place in the struct)
  short m_count;
  short m_nextNode;
  short m_nextMark;
};

extern SkidMarks *gSkidMarks;

// A node: unlinked, its next (or 0), linked after the node d away, and
// unlinked from its previous (its mark if it was the mark's first, else -1)
// or its next (that next)
void SkidNodeInit(SkidNode *n);
SkidNode *SkidNodeNext(SkidNode *n);
void SkidNodeLink(SkidNode *n, int d);
int SkidNodeUnlinkPrev(SkidNode *n);
SkidNode *SkidNodeUnlinkNext(SkidNode *n);
// A mark: emptied, and its first node taken (SKID_NONE: none)
void SkidMarkInit(SkidMark *s);
int SkidMarkTakeFirst(SkidMark *s);
// The pool: emptied; given its memory (as many nodes as fit, 1600 at most;
// what's left returned); a mark freed, a node taken out, a node's two ends
// placed by the matrix (its mark's box grown to them), the next node
void SkidMarksReset(SkidMarks *p);
int SkidMarksAlloc(SkidMarks *p, SkidNode *mem, u32 size);
void SkidMarksFreeMark(SkidMarks *p, int slot);
void SkidMarksFreeNode(SkidMarks *p, int i);
void SkidMarksAdvance(SkidMarks *p);
void SkidMarksPlace(SkidMarks *p, MATRIX *m, Vector3 *pos, int w, int slot);
// A mark started at pos (a is the wheel's matrix), and a node added to a
// handle's: the new handle (-1 when the handle's node was reused)
int SkidMarksStart(SkidMarks *p, int a, Vector3 *pos, int c);
int SkidMarksAdd(SkidMarks *p, int handle, int a, Vector3 *pos, int c);
// Drawn: the marks seen (a sphere around each, in front of the camera and
// within the frustum) flagged in the scratchpad, then drawn
void SkidMarksDraw(SkidMarks *p);
void SkidMarksCull(SkidMarks *p, u8 *seen);
void SkidMarksDrawSeen(SkidMarks *p, u8 *seen);
#ifdef __cplusplus
}
#endif

#endif

#ifndef LANGIMG_RENDER_H
#define LANGIMG_RENDER_H

#include "common.h"
#include "langimg/svector.h"
#include <libetc.h>
#include <libgte.h>
#include <sys/types.h>

// The world's renderer (chunks 65-66): World::Draw sets its state up in the
// scratchpad, World::DrawObjects projects, culls and bounds each object's faces
// and the Rnd functions subdivide them by their size on the screen and draw
// them. No class is known for it, so the names are plain.

// RenderVertex's m_uvBytes[1] and [3]: the GTE flagged its projection (any of
// RENDER_VERTEX_PROJ_OFF_SCREEN, of RENDER_VERTEX_PROJ_BAD_DEPTH), else 0
#define RENDER_VERTEX_FLAGGED 2
// The GTE's FLAG register >> RENDER_VERTEX_PROJ_SHIFT: SY2, SX2 saturated,
// MAC0's overflows, the divide's, SZ3's (all: off the screen); all but the
// first two
#define RENDER_VERTEX_PROJ_SHIFT 13
#define RENDER_VERTEX_PROJ_OFF_SCREEN 0x3F
#define RENDER_VERTEX_PROJ_BAD_DEPTH 0x3C
// RenderVertex::SplitEdge's length of an edge with a flagged end: past any
// split length
#define RENDER_VERTEX_SPLIT_ALWAYS 0x400

// A vertex, 20 bytes
struct RenderVertex {
  union {
    int m_posWord;  // only written, never read
    short m_pos[2]; // its position: x, y
  };
  union {
    int m_zWord;       // the word view of m_zDepth, moved whole
    short m_zDepth[2]; // 0: its z, 1: its depth
  };
  int m_colour;
  union {
    int m_screenWord;  // the word view of m_screen, moved whole
    short m_screen[2]; // its screen position
  };
  union {
    int m_uv;
    u8 m_uvBytes[4];  // 1 and 3: flags
    s8 m_uvSigned[4]; // the same bytes signed: [3] tested for 0 before a split
  };

  // A triangle and a quad subdivided: static, the recursion steps its first
  // vertex
  static void SubdivTri(RenderVertex *v0, RenderVertex *v1, RenderVertex *v2);
  static void SubdivQuad(RenderVertex *v0, RenderVertex *v1, RenderVertex *v2,
                         RenderVertex *v3);
  int FaceOnScreen(RenderVertex *v1, RenderVertex *v2, RenderVertex *v3);
  RenderVertex *SplitEdge(RenderVertex *other);
  void MidVertex(RenderVertex *other, RenderVertex *mid);
  void DrawQuad(RenderVertex *vertexB, RenderVertex *vertexC,
                RenderVertex *vertexD);
  void DrawEdge(RenderVertex *end);
  void DrawEdges(int count);
  // The vertex projected from its own position; next, the next point, kept as
  // this[1]'s position (render_vertex.cpp)
  void ProjectVertex(SVector *next);
};

// The renderer's state, kept in $t9 by the drawing functions
// The deepest ordering table entry RenderVertex::DrawQuad draws to
#define RENDER_OT_DEPTH_MAX 0x7FA

struct RenderState {
  short m_x0; // the screen's bounds
  short m_x1;
  short m_y0;
  short m_y1;
  u_long *m_ot;
  u8 *m_packet;            // the next free packet
  RenderVertex *m_freeVtx; // the next free vertex
  short m_clut;
  short m_tpage;
  short m_depthBias; // added to the depth
  s8 m_gouraud;
  s8 m_semiTrans;
  u8 m_unused1C;   // no use as a field (only its place in the struct)
  s8 m_subdivLeft; // the subdivisions left
  short m_centreX; // the screen's centre (its m_centreX)
  short m_centreY;
  short m_splitLength; // edges longer than this are split (gRndSplitLength)
  short m_frontScale;  // FaceIsFront's scale

  // Whether the face a, b, c (the vertices' positions) faces the camera, by
  // the scratchpad's state (render_world.cpp)
  static int FaceIsFront(SVector *pointA, SVector *pointB, SVector *pointC);
};

// The scratchpad (getScratchAddr(0)) while World::Draw's models are drawn: the
// state, then the vertices it hands out (RenderState::m_freeVtx)
struct RenderScratch {
  RenderState m_state;
  RenderVertex m_vertices[1]; // as many as fit
};
// (a constant: its fields' addresses fold)
RenderScratch *const gRenderScratch = (RenderScratch *)getScratchAddr(0);

// Edges longer than this are split (RenderState::m_splitLength; the race's
// setup sets it: 80, 190 with two views)
extern int gRndSplitLength;

#endif

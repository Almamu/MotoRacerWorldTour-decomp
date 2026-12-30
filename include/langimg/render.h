#ifndef LANGIMG_RENDER_H
#define LANGIMG_RENDER_H

#include "common.h"
#include "langimg/vector.h"
#include <libgte.h>
#include <sys/types.h>

// The world's renderer (chunks 65-66): WorldDraw sets its state up in the
// scratchpad, WorldDrawObjects projects, culls and bounds each object's faces
// and the Rnd functions subdivide them by their size on the screen and draw
// them. No class is known for it, so the names are plain.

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
  static void SubdivTri(RenderVertex *a, RenderVertex *b, RenderVertex *c);
  static void SubdivQuad(RenderVertex *a, RenderVertex *b, RenderVertex *c,
                         RenderVertex *d);
  int FaceOnScreen(RenderVertex *b, RenderVertex *c, RenderVertex *d);
  RenderVertex *SplitEdge(RenderVertex *b);
  void MidVertex(RenderVertex *b, RenderVertex *m);
  void DrawQuad(RenderVertex *b, RenderVertex *c, RenderVertex *d);
  void DrawEdge(RenderVertex *b);
  void DrawEdges(int n);
  // v projected from its own position; p, the next point, kept as v[1]'s
  // position (render_vertex.cpp)
  void ProjectVertex(SVECTOR *p);
};

// The renderer's state, kept in $t9 by the drawing functions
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
  short m_frontScale;  // RndFaceIsFront's scale
};

// Edges longer than this are split (RenderState::m_splitLength; the race's
// setup sets it: 80, 190 with two views)
extern int gRndSplitLength;

void WorldDrawObjects(void);
void WorldDraw(void);
// v shifted so its largest component has 22 significant bits (chunk_65's)
void VecShiftTo22Bits(Vector3 *v);
// Whether the face a, b, c (the vertices' positions) faces the camera
int RndFaceIsFront(SVECTOR *a, SVECTOR *b, SVECTOR *c);
// Block i's origin moved into the camera's frame (the GTE's translation), and
// its first point in the mesh's points
SVECTOR *WorldSetAnchor(int i, SVECTOR *points);

#endif

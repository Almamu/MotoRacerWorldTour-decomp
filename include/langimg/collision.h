#ifndef LANGIMG_COLLISION_H
#define LANGIMG_COLLISION_H

// The track's collision surface (chunk_04; docs/formats/sdf.md, "Collision",
// root 5): the faces the bikes ride on, coarser than the ground drawn, with a
// lookup grid of them; a position is tested against a face's edges in the
// face's own coordinates (its origin, 1/32 units), its height taken from the
// face's plane (or its second, past the split edge), and walked from face to
// face through their neighbours, an edge without one being a wall. Plain
// names, but for CollPos's constructor and destructor (a placeholder name).

#include "common.h"
#include "langimg/vector.h"
#include "psyq.h"

// A face (0x38 bytes). Its edges and split are `distance << 16 | angle` (12
// bits, 4096 a turn): a position is inside when it's in front of all of them
struct CollFace {
  int m_x;
  union {
    int m_y;      // 24.8: the origin's height, the surface type in the low byte
    s8 m_surface; // that byte (chunk_41)
  };
  int m_z;
  short m_nb[4]; // 0x0C: the neighbours behind each edge, as offsets (-0x7FFF:
                 // none, a wall)
  short m_plane[4];  // 0x14: the plane (its normal, x, y and z, and its offset)
  int m_edges[3];    // 0x1C: the edges (the fourth is 0x28)
  int m_edge3;       // bit 15: none, a triangle
  int m_split;       // 0x2C: the split edge (bit 15: none, one plane)
  short m_plane2[4]; // 0x30: the second plane
};

// The surface: its faces and their lookup grid
struct CollSurface {
  short m_count;
  CollFace *m_faces;
  u8 m_08[0x10];
  int m_w; // 0x18: the grid's size
  int m_d;
  int m_cell;          // 0x20: a grid cell's size (in position >> 12)
  short (*m_index)[2]; // 0x24: each cell's first and last face, or none
};

// Where a position is (0x20 bytes): its face, and the last position found
// inside it. The bike keeps one for its body and each wheel (bike.h)
struct CollPos {
  CollFace *m_face;
  int m_lastFace; // the face before (a CollFace *): set to m_face before it
                  // changes
  Vector3 m_pos;  // 0x08
  Vector3 m_14;   // the face's side plane hit (chunk_30's CollProbeFloor);
                  // otherwise only copied with the rest

  // Its constructor (made with no face) and destructor (chunk_04)
  CollPos();
  ~CollPos();
};

#ifdef __cplusplus
extern "C" {
#endif
// The face holding a position: from the previous one's neighbours, else
// (unless exact) through the grid (or all of them); -1 if none
int CollSurfaceFindFace(CollSurface *s, Vector3 *v, int prev, int exact);
int CollFindNearFace(CollFace *base, Vector3 *v, int n, CollFace *f);
int CollFacesFind(CollFace *f, Vector3 *v, int n,
                  int prev); // the first of n, or -1
int CollFaceContains(CollFace *f, Vector3 *v);
// A position in the face's coordinates (0 when out of reach) and back
int CollFaceToLocal(CollFace *f, Vector3 *v, SVECTOR *c);
void CollFaceFromLocal(CollFace *f, SVECTOR *c, Vector3 *v);
// Whether a local position is inside the face's edges; their distances in d
int CollFaceInsideLocal(CollFace *f, SVECTOR *c, int *d);
// a and b's distances from an edge, whether it's between them; a over a - b;
// a towards b by t (4.12); a moved onto the edge (when behind it) or where a to
// b crosses it
int CollEdgeDistances(void *self, int *edge, SVECTOR *a, SVECTOR *b, long *d);
int CollEdgeRatio(void *self, int a, int b);
void CollLerp(void *self, int t, SVECTOR *a, SVECTOR *b, SVECTOR *out);
int CollEdgeClamp(void *self, int *edge, SVECTOR *a, SVECTOR *b, SVECTOR *out);
// The floor's height under a position (24.8), its normal in n; a position
// pushed back out of the floor along it
int CollFaceHeight(CollFace *f, Vector3 *v, Vector3 *n);
void CollFacePushOut(CollFace *f, Vector3 *v, Vector3 *out, Vector3 *n);
// The position walked to v from its face, through the neighbours (10 steps at
// most): clamped onto a wall, whose edge it returns
int CollPosMove(CollPos *p, Vector3 *v);
// chunk_30's (self unread: its callers pass D_800CB2F0). v kept on the floor:
// five probes around it walked from c to their faces; bit 0 when the centre one
// is under the floor (v raised onto it), bit 1 when a side one is against a
// wall (v moved to the nearest, n its plane's normal when not 0)
int CollProbeFloor(void *self, Vector3 *v, CollPos *c, Vector3 *n);
// The same, v then pushed back out along the wall's normal, flat (bit 1)
int CollSlide(void *self, Vector3 *v, CollPos *c);
// A camera's position kept above the floor and off the walls, walked from c
// (its bike's walker, or its crashed rider's ground; chunks 29-30)
int CameraKeepClear(void *self, struct Camera *cam, CollPos *c);
#ifdef __cplusplus
}
#endif

#endif

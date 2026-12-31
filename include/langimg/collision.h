#ifndef LANGIMG_COLLISION_H
#define LANGIMG_COLLISION_H

// The track's collision surface (chunk_04; docs/formats/sdf.md, "Collision",
// root 5): the faces the bikes ride on, coarser than the ground drawn, with a
// lookup grid of them; a position is tested against a face's edges in the
// face's own coordinates (its origin, 1/32 units), its height taken from the
// face's plane (or its second, past the split edge), and walked from face to
// face through their neighbours, an edge without one being a wall. CollFace,
// CollSurface and CollPos are placeholder names; the probes stay plain.

#include "common.h"
#include "langimg/svector.h"
#include "langimg/vecmath.h"
#include "langimg/vector.h"
#include <libgte.h>

// A face's edge by halves: its angle (12 bits, 4096 a turn; bit 15 set: none)
// and its distance
struct CollEdge {
  short m_angle;
  short m_distance;

  // A vector on x and z from the angle (an index of rcossin_tbl; negative:
  // none, the zero vector), with fractionBits bits of fraction (plane.cpp)
  void Direction(Vector3 *dir, int fractionBits) const;
};

// A face (0x38 bytes). Its edges and split are `distance << 16 | angle`
// (CollEdge): a position is inside when it's in front of all of them
#define COLL_FACE_EDGE_COUNT 4      // a face's edges (m_nb, m_edges)
#define COLL_FACE_NB_NONE (-0x7FFF) // m_nb: no neighbour, a wall
#define COLL_FACE_EDGE_NONE 0x8000  // m_edges[3]'s, m_split's bit 15: none
#define COLL_FACE_ANGLE_MASK 0xFFF  // an edge's angle (rcossin_tbl's index)
#define COLL_FACE_LOCAL_SHIFT 5 // a local position: a position's offset >> 5
// CollFace::m_surface's low bits: the ground's kind, SURFACE_*
#define COLL_SURFACE_MASK 7

struct CollFace {
  // The ground's kinds (m_surface & COLL_SURFACE_MASK; MotoBase::FrontSurface,
  // RearSurface). The data's names aren't known: these say what the code does
  // with each (CobjetMotoHumain::SurfaceGrip, MotoAi's line, the rolling and
  // skid sounds, the shades)
  enum {
    SURFACE_TRACK,    // the track: full grip, the AI on its line
    SURFACE_LOW_GRIP, // off it: the road bikes' grip 0.3, the speed tracks'
                      // earth sound, the crash's dust
    SURFACE_LOOSE,    // off it, loose: the road bikes' grip 0.2, earth sound
    SURFACE_ROUGH,    // off it, loose and low grip (but on track 8); the
                      // motocross tracks' wooden bridge sound
    SURFACE_KERB,     // full grip, the speed tracks' vibration sound; the
                  // supercross AI neither jumps nor leans on it, the others'
                  // bikes hold their speed
    SURFACE_SOFT,   // loose, silent
    SURFACE_SHADED, // the track in shade (the bikes and cars darker, the road
                    // bikes' sounds with reverb); on the trial tracks the
                    // ground that ends a run (a wheel low on it)
    SURFACE_SHADED_LIGHT // the same, a lighter shade
  };

  int m_x;
  union {
    int m_y;      // 24.8: the origin's height, the surface type in the low byte
    s8 m_surface; // that byte (chunk_41): SURFACE_*
  };

  int m_z;
  short m_nb[COLL_FACE_EDGE_COUNT]; // 0x0C: the neighbours behind each edge, as
                                    // offsets
                                    // (-0x7FFF: none, a wall)
  short m_plane[4]; // 0x14: the plane (its normal, x, y and z, and its offset)
  union {
    int m_edges[COLL_FACE_EDGE_COUNT]; // 0x1C: the edges (the fourth's bit 15:
                                       // none, a triangle)
    CollEdge m_edgeParts[COLL_FACE_EDGE_COUNT]; // the same, by halves
  };
  int m_split;       // 0x2C: the split edge (bit 15: none, one plane)
  short m_plane2[4]; // 0x30: the second plane

  int FindNearFace(Vector3 *v, int n, CollFace *f);
  int FindIn(Vector3 *v, int n, CollFace *prev); // the first of n, or -1
  int Contains(Vector3 *v);
  // A position in the face's coordinates (0 when out of reach) and back
  int ToLocal(Vector3 *v, SVector *c);
  void FromLocal(SVector *c, Vector3 *v);
  // Whether a local position is inside the face's edges; their distances in d
  int InsideLocal(SVector *c, int *d);
  // The floor's height under a position (24.8), its normal in n; a position
  // pushed back out of the floor along it
  int Height(Vector3 *v, Vector3 *n);
  void PushOut(Vector3 *v, Vector3 *out, Vector3 *n);
  // a and b's distances from an edge, whether it's between them; a over a -
  // b; a towards b by t (4.12); a moved onto the edge (when behind it) or where
  // a to b crosses it. The face itself is unread
  int EdgeDistances(int *edge, SVector *a, SVector *b, long *d);
  int EdgeRatio(int a, int b);
  void Lerp(int t, SVector *a, SVector *b, SVector *out);
  int EdgeClamp(int *edge, SVector *a, SVector *b, SVector *out);
};

// The surface: its faces and their lookup grid
struct CollSurface {
  short m_count;
  CollFace *m_faces;
  u8 m_pad08[0x10];
  int m_w; // 0x18: the grid's size
  int m_d;
  int m_cell;          // 0x20: a grid cell's size (in position >> 12)
  short (*m_index)[2]; // 0x24: each cell's first and last face, or none

  // The face holding a position: from the previous one's neighbours, else
  // (unless exact) through the grid (or all of them); -1 if none
  int FindFace(Vector3 *v, CollFace *prev, int exact);
  inline CollFace *FaceAt(Vector3 *p); // the face at p, or 0 (below)
};

// Where a position is (0x20 bytes): its face, and the last position found
// inside it. The bike keeps one for its body and each wheel (bike.h)
#define COLL_POS_MOVE_STEPS 10 // the faces CollPos::Move walks through at most

struct CollPos {
  CollFace *m_face;
  CollFace *m_lastFace; // the face before: set to m_face before it changes
                        // (-1 for a shadow's camera)
  Vector3 m_pos;        // 0x08
  Vector3 m_sidePlane;  // the face's side plane hit (chunk_30's
                        // CamCollider::ProbeFloor); otherwise only copied with
                        // the rest

  // Its constructor (made with no face) and destructor (chunk_04)
  CollPos();
  ~CollPos();
  // s's face, last face and position copied, not its side plane (bike.cpp's)
  inline void CopyPosition(CollPos *s);

  // The position walked to v from its face, through the neighbours (10 steps at
  // most): clamped onto a wall, whose edge it returns
  int Move(Vector3 *v);

  // s copied: its faces, then its two vectors (each read first)
  void CopyFrom(CollPos *s) {
    m_face = s->m_face;
    m_lastFace = s->m_lastFace;
    m_pos.Set(s->m_pos);
    m_sidePlane.Set(s->m_sidePlane);
  }
  // Given face c (its old one kept as the last) and position p
  void Place(CollFace *c, Vector3 *p) {
    CollFace *old = m_face;

    m_face = c;
    m_lastFace = old;
    m_pos.Set(*p);
  }
};

// g's face at p, or 0
inline CollFace *CollSurface::FaceAt(Vector3 *p) {
  CollFace *c = 0;
  int k = FindFace(p, 0, 0);

  if (k != -1) {
    c = &m_faces[k];
  }
  return c;
}

// The probes ProbeFloor walks (the centre, then four around it:
// gCamProbeOffsets)
#define CAM_COLLIDER_PROBE_COUNT 5

// What keeps the cameras clear of the ground and walls (chunk_30's;
// racecamera.cpp): its one object, gCamCollider, is only passed as this
// (a word nothing reads)
struct CamCollider {
  // What ProbeFloor and Slide return
  enum { HIT_FLOOR = 1, HIT_WALL = 2 };

  int m_unused;

  // v kept on the floor: five probes around it walked from c to their faces;
  // HIT_FLOOR when the centre one is under the floor (v raised onto it),
  // HIT_WALL when a side one is against a wall (v moved to the nearest, n its
  // plane's normal when not 0)
  int ProbeFloor(Vector3 *v, CollPos *c, Vector3 *n);
  // The same, v then pushed back out along the wall's normal, flat (HIT_WALL)

  int Slide(Vector3 *v, CollPos *c);
  // A camera's position kept above the floor and off the walls, walked from c
  // (its bike's walker, or its crashed rider's ground; chunks 29-30)
  int KeepClear(struct Camera *cam, CollPos *c);
};
extern CamCollider gCamCollider;

#endif

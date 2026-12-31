#ifndef LANGIMG_BACKDROP_H
#define LANGIMG_BACKDROP_H

#include "common.h"
#include "langimg/matrix.h"
#include "langimg/svector.h"
#include "langimg/vector.h"
#include <libetc.h>
#include <libgte.h>
#include <sys/types.h>

// The backdrop (chunks 64-65): the scenery behind everything, the race's
// object at 0xC60. Drawn per player into the ordering table's entries past
// the depths' (0x8BB-0x8BF), its faces clipped against its own view planes.
// No class is known for it, so the names are plain.

// A face of its models (28 bytes): its points' indices first, as
// Backdrop::DrawTris/Quads read them, then its colour (or with Gouraud shading
// the colours' address), texture and flags, as Backdrop::DrawFace reads them
#define BACKDROP_TEXTURE_SLOTS 14 // the faces' texture slots (gFaceTextures)

// m_flags' points less one start here
#define BACKDROP_FACE_POINTS_SHIFT 27
// m_tpage before SetTexturePage: a slot below BACKDROP_TEXTURE_SLOTS, or one
// of these: the frame buffer not being drawn to, or none
#define BACKDROP_FACE_TPAGE_OTHER_FRAME 0x40
#define BACKDROP_FACE_TPAGE_NONE 0xFFFF

struct BackdropFace {
  int m_p01; // its first two points (16 bits each)
  union {
    u16 m_p2; // the third
    int m_p2w;
  };
  union {
    int m_color;   // its colour
    int *m_colors; // with Gouraud shading, its points' colours
  };
  u16 m_uv0; // the texture coordinates of the first point
  u16 m_clut;
  u16 m_uv1;
  u16 m_tpage;
  u16 m_uv2, m_uv3;
  // m_flags: the semi-transparency's rate in bits 11-12, the points less one
  // from BACKDROP_FACE_POINTS_SHIFT
  enum { FLAG_TEXTURED = 1, FLAG_GOURAUD = 4 };
  u32 m_flags; // FLAG_*

  // Its texture page set from its slot (m_tpage; uilist.cpp)
  void SetTexturePage();
};

// The texture slots' textures (Vrm::s_table's ids; uilist.cpp)
extern int gFaceTextures[BACKDROP_TEXTURE_SLOTS];

// A clipped vertex, 20 bytes: the view-space point (the screen position at 0
// once projected)
struct BackdropClipVertex {
  int m_x, m_y, m_z; // the point (x, y at 0 once projected)
  int m_color;       // the colour
  union {
    int w;
    struct {
      u16 uv;
      short d; // the distance to the plane clipped against
    } h;
  } m_uvd; // its UV and distance
};
// Backdrop::DrawFace's packets: a 3-byte link and a length, then words
struct BackdropPolyGT3 {
  u8 addr[3]; // the link to the next packet (P_TAG's addr)
  u8 len;
  int c0, xy0;
  u16 uv0, clut;
  int c1, xy1;
  u16 uv1, tpage;
  int c2, xy2;
  u16 uv2, pad;
};
struct BackdropPolyFT3 {
  u8 addr[3]; // the link to the next packet (P_TAG's addr)
  u8 len;
  int c0, xy0;
  u16 uv0, clut;
  int xy1;
  u16 uv1, tpage;
  int xy2;
  u16 uv2, pad;
};
struct BackdropPolyG3 {
  u8 addr[3]; // the link to the next packet (P_TAG's addr)
  u8 len;
  int c0, xy0, c1, xy1, c2, xy2;
};
struct BackdropPolyF3 {
  u8 addr[3]; // the link to the next packet (P_TAG's addr)
  u8 len;
  int c0, xy0, xy1, xy2;
};

class Cobjet; // cobjet.h
struct Screen;
// The ordering table's entries a backdrop is drawn into, past the depths': the
// draw offset put back (drawn last, the table runs from its end), its faces'
// (less their rate), the screen's tile and its draw offset (drawn first)
#define BACKDROP_OT_OFFSET_BACK 0x8BB
#define BACKDROP_OT_FACES 0x8BE
#define BACKDROP_OT_SCREEN 0x8BF
// A clip plane as the GTE's control words take it: its x and y (16 bits
// each, x low) and its z
struct BackdropClipPlane {
  int m_xy;
  int m_z;
};

#define BACKDROP_CLIP_PLANE_COUNT 4

// The scratchpad (getScratchAddr(0)) while a backdrop is drawn
struct BackdropScratch {
  SVector *m_points[4]; // a face's points
  BackdropClipPlane m_planes[BACKDROP_CLIP_PLANE_COUNT];
  u8 m_clip[0x3D0]; // each point's clip flags
};
// (a constant: its fields' addresses fold)
BackdropScratch *const gBackdropScratch = (BackdropScratch *)getScratchAddr(0);

struct Backdrop {
  Cobjet *m_object; // the scene's object whose models it draws (by its LODs)
  int m_divXZ;      // Backdrop::Matrix: the camera's offset from it, scaled by
               // m_scaleXZ (x, z) and m_scaleY (y), times m_mul over m_divXZ
               // (x, z) and m_divY (y)
  int m_divY;
  int m_posX; // its position
  int m_posZ;
  int m_posY;
  int m_scale;
  int m_scaleXZ;
  int m_scaleY;
  int m_mul;
  Vector3 m_planes[2][5]; // each player's five view planes
  int m_projDist[2];      // and projection distance
  int m_player;

  // The player's five view planes and projection distance, from a projection
  // of its own on the screen (its size) with the field of view baseFov
  void SetView(int player, Screen *screen, int baseFov);
  void GetMatrix(Matrix *out);
  void Draw(int player, int half);
  // A face drawn, its points' addresses in the scratchpad
  void DrawFace(BackdropFace *face);
  // A model's count triangles (quads) from face on, their points points
  void DrawTris(SVector *points, BackdropFace *face, int count);
  void DrawQuads(SVector *points, BackdropFace *face, int count);
};

// The polygon a of n points clipped against a plane (each point's distance to
// it in m_uvd.h.d) into b: the new count (render.cpp)
extern "C" int ClipPolygonPlane(BackdropClipVertex *a, BackdropClipVertex *b,
                                int n);

#endif

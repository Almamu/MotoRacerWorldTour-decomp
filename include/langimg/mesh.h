#ifndef LANGIMG_MESH_H
#define LANGIMG_MESH_H

#include "common.h"
#include "langimg/matrix.h"
#include "langimg/svector.h"
#include "langimg/vector.h"
#include "langimg/vrm.h"
#include <libgte.h>
#include <sys/types.h>

struct Sphere; // frustum.h

// The faces of a mesh as chunk_52's and chunk_52b's drawers take them: the
// points' indices (16 bits each) into the mesh's SVECTORs, the colours or UVs,
// and the flags (bit 30: drawn from behind, bit 7: darker from behind, bits
// 5-6: the blending, bits 11-12: the depth's bias).

// A textured quad: its four points' indices (in pairs), its UVs, CLUT and
// texture page
struct MeshQuad {
  u_long m_p01; // points 0 and 1
  u_long m_p23; // points 2 and 3
  int m_colour;
  u_long m_uv0; // UV0 and CLUT
  u_long m_uv1; // UV1 and texture page
  u16 m_uv3;    // UV3
  u16 m_uv2;    // UV2
  int m_flags;  // bits 11-12: the depth's bias

  // Drawn on its own with the points v, its packet's code (a sprite's quad)
  void Draw(SVector *v, u_long code);
};
// A flat triangle: its points' indices, its colour and flags
struct MeshTri {
  u_long m_p01;        // points 0 and 1
  u16 m_p2;            // point 2
  u16 m_p3;            // never read (a quad's fourth point)
  u_long m_colour;     // the colour and code
  u8 m_unusedUVs[0xC]; // a textured face's UVs' place, not read
  int m_flags;         // as FaceTri's
};
// A Gouraud-shaded triangle: as MeshTri, its three colours through a pointer
struct MeshTriG {
  u_long m_p01;        // points 0 and 1
  u16 m_p2;            // point 2
  u16 m_p3;            // never read
  u_long *m_colours;   // the colours (and code)
  u8 m_unusedUVs[0xC]; // a textured face's UVs' place, not read
  int m_flags;
};
// A Gouraud-shaded quad: as MeshQuad, its four colours through a pointer
struct MeshQuadG {
  u_long m_p01; // points 0 and 1
  u_long m_p23; // points 2 and 3
  u_long *m_colours;
  u8 m_unusedUVs[0xC]; // a textured face's UVs' place, not read
  int m_flags;
};

// The same four faces (0x1C bytes) as the old chunks 53-54's drawers
// (Model::DrawG4Semi on, and the Env and Cell sets) read them: their UV words
// as ints, their flags unsigned. One layout each with MeshTri, MeshTriG,
// MeshQuad and MeshQuadG, not merged with them yet (their fields' types
// differ). Their drawers (Model::DrawF3 to Model::DrawGT4, the Semi, Env and
// Cell sets) are Model's static methods taking the first face: they're the
// entries of the gModelDrawByKind and gModelDrawByKindCell tables, called
// through them by the face kind, not methods of one face. A triangle: its three
// points' indices, its packet's words, its flags
struct FaceTri {
  u32 m_p01;    // the first two points
  u16 m_p2;     // the third
  u16 m_p3;     // never read (a quad's fourth point)
  u32 m_colour; // the colour and code
  int m_uv0;    // the first UV and the CLUT
  int m_uv1;    // the second and the page
  u16 m_uv2;    // the third
  u16 m_uv3;    // never read (a quad's fourth UV)
  // m_flags (every face's): bits 11-12 the depth's bias, in 32 entries
  // (signed), bit TWO_SIDED_BIT drawn from behind, FLAG_DARK_BEHIND
  enum {
    FLAG_DARK_BEHIND = 0x80, // darker from behind
    TWO_SIDED_BIT = 30
  };
  u32 m_flags;
};
// A shaded triangle: its three colours (and the code) through a pointer
struct FaceTriG {
  u32 m_p01;
  u16 m_p2;
  u16 m_p3; // never read
  u32 *m_colours;
  int m_uv0;
  int m_uv1;
  u16 m_uv2;
  u16 m_uv3; // never read
  u32 m_flags;
};
// A quad: its four points' indices (in pairs), its packet's words, its flags
struct FaceQuad {
  u32 m_p01;    // the first two points
  u32 m_p23;    // the last two
  u32 m_colour; // the colour and code
  int m_uv0;    // the first UV and the CLUT
  int m_uv1;    // the second and the page
  u16 m_uv3;    // the fourth
  u16 m_uv2;    // the third
  u32 m_flags;  // flags, as FaceTri's
};
// A shaded quad: its four colours (and the code) through a pointer
struct FaceQuadG {
  u32 m_p01;
  u32 m_p23;
  u32 *m_colours;
  int m_uv0;
  int m_uv1;
  u16 m_uv3;
  u16 m_uv2;
  u32 m_flags;
};

// A quad as chunk_56's shadows and chunk_61c's MeshFaceInit build one: its
// points' indices, its colour and code, its texture's 12 bytes and its flags
// (the same 0x1C bytes as MeshQuad)
// A face's colour and code, by byte. Four-aligned it is SImode (copied as a
// word), a pseudo until its address escapes (the race panel's shadow keeps it
// on the stack after the rest of the frame, as the original)
struct MeshColour {
  u8 r, g, b, a;

  // grey g and code c
  void SetGrey(u8 g, int c) {
    a = c;
    r = g;
    this->g = g;
    b = g;
  }
} __attribute__((aligned(4)));

struct MeshFace {
  // m_flags' bits 27-28: its last point's index (3, a quad; 2, a triangle)
  enum {
    LAST_POINT_MASK = 0x18000000,
    LAST_POINT_SHIFT = 27,
    LAST_POINT_TRIANGLE = 2 << LAST_POINT_SHIFT,
    LAST_POINT_QUAD = 3 << LAST_POINT_SHIFT,
    // FLAG_COLOURED alone: its colour in m_colour; with FLAG_SHADED, its
    // corners' in m_colours (CanimSide's reads)
    FLAG_SHADED = 4,
    FLAG_COLOURED = 0x20000,
    COLOUR_MASK = 0xFFFFFF // m_colour's (and m_colours') colour, the code above
  };

  u16 m_points[4];
  union {
    int m_colour;      // 0x08: the colour (and the code)
    u32 *m_colours;    // or its corners' colours (FLAG_SHADED; CanimSide)
    u8 m_rgb[4];       // the colour's bytes
    MeshColour m_rgba; // the same, as one
  };
  VrmTexture m_tex; // 0x0C
  u32 m_flags; // 0x18: the code it's made with, | LAST_POINT_QUAD once it has
               // its points

  MeshFace() {}
  MeshFace(int code, const MeshColour *col, u16 p0, u16 p1, u16 p2, u16 p3) {
    m_rgba = *col;
    m_flags = code;
    SetPoints(p0, p1, p2, p3);
  }
  // chunk_61c's: a quad, its code, colour (*col) and points, returned by value
  // (the race panel's shadow copies it after the call)
  static MeshFace Quad(int code, const MeshColour *col, u16 p0, u16 p1, u16 p2,
                       u16 p3);
  void SetPoints(u16 p0, u16 p1, u16 p2, u16 p3); // and its points alone
};

// A model's cells (Model::DrawCells; 0x30 bytes): their count at
// 0xA (a power of two), the spheres the frustum tests (m_spheres), and the
// codes (m_codes). ModelMesh::Part allocates and frees the arrays by kind,
// sized by the mesh's faces or points or by the counts here. The arrays without
// names are only allocated and freed here (ModelMesh::Part, ~ModelCells): no
// reader tells what they hold, so they're m_unusedKind* by the kind that makes
// them.
struct ModelCells {
  // a mesh of copies (Model::DrawCopies): per group, 16 words, each part's run
  // of positions (the first, and << 16 the length)
  void *m_copyRuns;
  void *m_copyPositions; // the copies' positions (12 bytes each; kind 5)
  u16 m_copyCount;       // how many m_copyPositions
  u8 m_count;            // 0x0A
  u8 m_sphereCount;      // how many spheres
  s8 *m_codes;         // the faces' codes: two bytes each, the depth's and the
                       // cell's
  Sphere *m_spheres;   // the spheres (kind 4)
  u8 m_unused14[4];    // nothing reads or writes them
  void *m_unusedKind7; // kind 7
  void *m_unusedKind8; // kind 8
  u32 *m_envUVs;       // Model::EnvMapUVs's: a word per point (kind 6)
  void *m_unusedKind1; // 12 bytes per face (kind 1)
  void *m_unusedKind2; // a word per face (kind 2)
  void *m_unusedKind3; // 12 bytes per face (kind 3)

  // chunk_56's: made zeroed, and deleted with its arrays
  ModelCells();
  ~ModelCells();
};

// A model's mesh (0x2C bytes): its faces and points. chunk_56's shadows
// keep one of their own (shadow.h, ModelMesh::DrawFT4Faces)
struct ModelMesh {
  short m_faceCount;  // 0x00
  u8 m_unused02[2];   // nothing reads or writes them
  short m_pointCount; // 0x04
  enum {
    FLAG_OWN_FACES = 1, // its faces are its own (ModelMesh::Free deletes them)
    FLAG_CELLS = 2,     // drawn by cells (m_cells)
    FLAG_ENV_MAP = 4    // environment mapped
  };
  u8 m_flags; // 0x06: FLAG_*
  // zeroed by ModelMesh::Reset, never read (the bounding sphere's centre, by
  // its place before m_radius)
  Vector3 m_unusedCentre;
  int m_radius;      // 0x14: its bounding sphere's (chunk_18's fog culls by it)
  SVector *m_points; // 0x18: its points
  void *m_faces;     // 0x1C: its faces (mesh.h's, by kind)
  int m_unused20;    // only cleared (ModelMesh::Reset)
  void *m_unused24;  // freed with the mesh, never set or read here
  ModelCells *m_cells; // 0x28

  // chunk_56's: a mesh made empty, reset, its arrays freed, and destroyed
  // (its arrays freed)
  ModelMesh();
  void Reset();
  void Free();
  ~ModelMesh();
  // chunk_56's: one of the cells' arrays (kind 1-8; kind 0, freeing only: the
  // cells themselves) allocated if missing, or freed
  void Part(int kind, int alloc);
  // chunk_52a's: its faces drawn as textured quads by matrix e (chunk_56's
  // shadows)
  void DrawFT4Faces(Matrix *e, int d);
};

// A model (gModels' items)
struct Model {
  short m_unused00;  // never read or written
  ModelMesh *m_mesh; // 0x04
  int m_scale; // Model::SetMatrix's scale (ModelTable::SetZScales: m_zsf3/4 by
               // it)
  u16 m_zsf3, m_zsf4; // 0x0C: the Z averages' scale factors
  u16 m_codes[1]; // 0x10: a kind in the low 6 bits, a count above (0: the end)

  // Its mesh's faces and points
  MeshFace *Faces() { return (MeshFace *)m_mesh->m_faces; }
  SVector *Points() { return m_mesh->m_points; }
  // Drawn by the matrix: by cells or by faces (by its mesh's flags), as a
  // sprite, or as copies (draw.cpp)
  void Draw(Matrix *e);
  void DrawSprite(Matrix *m);
  void DrawCopies(Matrix *m);
  void DrawFaces();
  // Its cells drawn (by gModelDrawByKindCell)
  void DrawCells();

  // The GTE's matrices for drawing by matrix e: the camera's view times e, the
  // translation scaled (draw.cpp)
  static void SetMatrix(Matrix *e, int scale);
  // The drawers by face kind, gModelDrawByKind's entries: n faces from f, by
  // the points v (draw.cpp; the Env set draw_env.cpp)
  static void DrawF3(MeshTri *t, SVector *v, int n);
  static void DrawF3Semi(MeshTri *t, SVector *v, int n);
  static void DrawG3(MeshTriG *t, SVector *v, int n);
  static void DrawG3Semi(MeshTriG *t, SVector *v, int n);
  static void DrawF4(MeshQuad *t, SVector *v, int n);
  static void DrawF4Semi(FaceQuad *f, SVector *v, int n);
  static void DrawG4(MeshQuadG *t, SVector *v, int n);
  static void DrawG4Semi(FaceQuadG *f, SVector *v, int n);
  static void DrawFT3(FaceTri *f, SVector *v, int n);
  static void DrawGT3(FaceTriG *f, SVector *v, int n);
  static void DrawFT4(FaceQuad *f, SVector *v, int n);
  static void DrawGT4(FaceQuadG *f, SVector *v, int n);
  static void DrawF3Env(FaceTri *f, SVector *v, int n);
  static void DrawG3Env(FaceTriG *f, SVector *v, int n);
  static void DrawF4Env(FaceQuad *f, SVector *v, int n);
  static void DrawG4Env(FaceQuadG *f, SVector *v, int n);
  static void DrawFT3Env(FaceTri *f, SVector *v, int n);
  static void DrawGT3Env(FaceTriG *f, SVector *v, int n);
  static void DrawFT4Env(FaceQuad *f, SVector *v, int n);
  static void DrawGT4Env(FaceQuadG *f, SVector *v, int n);
  // gModelDrawByKindCell's: as above, a face drawn when its code's cell (c,
  // two bytes a face) is visible
  static void DrawF4Cell(FaceQuad *f, SVector *v, int n, s8 *c);
  static void DrawFT3Cell(FaceTri *f, SVector *v, int n, s8 *c);
  static void DrawGT3Cell(FaceTriG *f, SVector *v, int n, s8 *c);
  static void DrawFT4Cell(FaceQuad *f, SVector *v, int n, s8 *c);
  static void DrawGT4Cell(FaceQuadG *f, SVector *v, int n, s8 *c);
  // chunk_54c's: an environment-mapped mesh's UVs (n points a, into b) from
  // matrix e and the eye v, and the model's colour applied to a packet
  static void EnvMapUVs(Matrix *e, Vector3 *v, SVector *a, u32 *b, int n);
  static void ApplyColour(u8 *p, u32 c);
};

// The model drawers' state (chunk_52a's .data), which the callers set before
// drawing
extern int gModelPalette; // added to each face's first UV word, moving its CLUT
                          // (a palette << 24)
extern int gModelColour;  // the colour the model's packets are tinted to
                          // (0x808080 none)
extern Model *gModelInScratch; // the model whose points the scratchpad holds
                               // (0: none)

#endif

#ifndef LANGIMG_MESH_H
#define LANGIMG_MESH_H

#include "common.h"
#include "langimg/matrix.h"
#include "langimg/svector.h"
#include "langimg/vector.h"
#include "langimg/vrm.h"
#include <libetc.h>
#include <libgte.h>
#include <sys/types.h>

struct Sphere; // frustum.h

// The GTE's FLAG register (control 31) as the drawers test it after a
// projection: the bits that drop a face
// the screen's X and Y saturated (SX2, SY2) and MAC0's negative overflow
#define GTE_FLAG_SCREEN 0xE000
// the overflows and saturations of MAC1-3, IR1-3, MAC0, the divide and the
// depth
#define GTE_FLAG_ERRORS_BUT_SCREEN 0x7FC70000
// all of them
#define GTE_FLAG_ERRORS (GTE_FLAG_ERRORS_BUT_SCREEN | GTE_FLAG_SCREEN)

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

// the halvings' count, the full size included
#define FACE_TRI_MIPMAP_LEVELS 4
#define FACE_TRI_TWO_SIDED_BIT 30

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
  // (signed), bit FACE_TRI_TWO_SIDED_BIT drawn from behind, FLAG_DARK_BEHIND
  enum {
    FLAG_DARK_BEHIND = 0x80, // darker from behind
    FLAG_MIPMAP = 0x200      // its UVs halved by its depth (the cells' drawers)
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

// A quad as chunk_56's shadows and chunk_61c's MeshFace::Quad build one: its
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

#define MESH_FACE_LAST_POINT_MASK 0x18000000
#define MESH_FACE_LAST_POINT_SHIFT 27
// m_colour's (and m_colours') colour, the code above
#define MESH_FACE_COLOUR_MASK 0xFFFFFF

struct MeshFace {
  // m_flags' bits 27-28: its last point's index (3, a quad; 2, a triangle)
  enum {
    LAST_POINT_TRIANGLE = 2 << MESH_FACE_LAST_POINT_SHIFT,
    LAST_POINT_QUAD = 3 << MESH_FACE_LAST_POINT_SHIFT,
    // FLAG_COLOURED alone: its colour in m_colour; with FLAG_SHADED, its
    // corners' in m_colours (CanimSide's reads)
    FLAG_SHADED = 4,
    FLAG_COLOURED = 0x20000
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
  // chunk_56's: one of the cells' arrays (PART_*; PART_CELLS, freeing only:
  // the cells themselves) allocated if missing, or freed. The kinds' numbers
  // are ModelCells' m_unusedKind* names.
  enum {
    PART_CELLS,
    PART_KIND1,
    PART_KIND2,
    PART_KIND3,
    PART_SPHERES,
    PART_COPY_POSITIONS,
    PART_ENV_UVS,
    PART_KIND7,
    PART_KIND8
  };
  void Part(int kind, int alloc);
  // chunk_52a's: its faces drawn as textured quads by matrix e (chunk_56's
  // shadows)
  void DrawFT4Faces(Matrix *e, int d);
};

// a colour word's grey: textures left as they are
#define MODEL_COLOUR_NEUTRAL 0x808080
// m_codes' words: the kind (gModelDrawByKind's index) and the faces' count
#define MODEL_CODE_KIND_MASK 0x3F
#define MODEL_CODE_COUNT_SHIFT 6
// the codes drawn at most (Model::DrawFaces, DrawCells)
#define MODEL_MAX_RUNS 25
#define MODEL_KIND_COUNT 25 // the face kinds (Model::KIND_*)
// The scratchpad (getScratchAddr(0)) as the drawers use it: Model::DrawFaces's
// and Model::DrawCopies's copy of the points and faces from its start,
// Model::DrawCells's table, the matrix Model::SetMatrix builds and the stack
// Model::Draw moves there (its top inside the matrix: the GTE holds it by then)
#define MODEL_SCRATCH_COPY_SIZE 0x378 // the copy's room, before the matrix
#define MODEL_SCRATCH_STACK ((long)getScratchAddr(0xFC)) // 0x1F8003F0

// Model::DrawCells's table: the cells' ordering table, its shift and the
// cells' visible flags. The cells' drawers read the shift and the table
// through pointers to them (as plain words; read as the struct's fields, the
// scheduler moves the loads past the packet's stores).
struct ModelCellTable {
  int m_shift; // the cell's index's shift in the ordering table
  u32 *m_ot;   // the cells' ordering table
  s8 m_visible[MODEL_SCRATCH_COPY_SIZE - 8]; // a flag per cell

  // Called on gModelScratch's, the fields' addresses stay constants (lui and
  // sw through $at), as the original's; written as gModelScratch->m_cells's
  // fields, the scratchpad's address takes a register
  void Set(int shift, u32 *ot) {
    m_shift = shift;
    m_ot = ot;
  }
};

struct ModelScratch {
  union {
    u8 m_copy[MODEL_SCRATCH_COPY_SIZE]; // the points, then the faces
    ModelCellTable m_cells;
  };
  u8 m_unused378[0x68];
  Matrix m_view; // 0x3E0: the camera's view times the model's
};
// The scratchpad as the drawers use it (a constant: its fields' addresses fold)
ModelScratch *const gModelScratch = (ModelScratch *)getScratchAddr(0);

// A model (gModels' items)
struct Model {
  // The face kinds, the drawers' tables' indices (0-4 have no drawer)
  enum {
    KIND_F3 = 5,
    KIND_F3_SEMI,
    KIND_G3,
    KIND_G3_SEMI,
    KIND_F4,
    KIND_F4_SEMI,
    KIND_G4,
    KIND_G4_SEMI,
    KIND_FT3,
    KIND_GT3,
    KIND_FT4,
    KIND_GT4,
    KIND_F3_ENV,
    KIND_G3_ENV,
    KIND_F4_ENV,
    KIND_G4_ENV,
    KIND_FT3_ENV,
    KIND_GT3_ENV,
    KIND_FT4_ENV,
    KIND_GT4_ENV
  };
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
  // The drawers by face kind, gModelDrawByKind's entries: count faces from
  // faces, by the points (draw.cpp; the Env set draw_env.cpp)
  static void DrawF3(MeshTri *faces, SVector *points, int count);
  static void DrawF3Semi(MeshTri *faces, SVector *points, int count);
  static void DrawG3(MeshTriG *faces, SVector *points, int count);
  static void DrawG3Semi(MeshTriG *faces, SVector *points, int count);
  static void DrawF4(MeshQuad *faces, SVector *points, int count);
  static void DrawF4Semi(FaceQuad *faces, SVector *points, int count);
  static void DrawG4(MeshQuadG *faces, SVector *points, int count);
  static void DrawG4Semi(FaceQuadG *faces, SVector *points, int count);
  static void DrawFT3(FaceTri *faces, SVector *points, int count);
  static void DrawGT3(FaceTriG *faces, SVector *points, int count);
  static void DrawFT4(FaceQuad *faces, SVector *points, int count);
  static void DrawGT4(FaceQuadG *faces, SVector *points, int count);
  static void DrawF3Env(FaceTri *faces, SVector *points, int count);
  static void DrawG3Env(FaceTriG *faces, SVector *points, int count);
  static void DrawF4Env(FaceQuad *faces, SVector *points, int count);
  static void DrawG4Env(FaceQuadG *faces, SVector *points, int count);
  static void DrawFT3Env(FaceTri *faces, SVector *points, int count);
  static void DrawGT3Env(FaceTriG *faces, SVector *points, int count);
  static void DrawFT4Env(FaceQuad *faces, SVector *points, int count);
  static void DrawGT4Env(FaceQuadG *faces, SVector *points, int count);
  // gModelDrawByKindCell's: as above, a face drawn when its code's cell (codes,
  // two bytes a face) is visible
  static void DrawF4Cell(FaceQuad *faces, SVector *points, int count,
                         s8 *codes);
  static void DrawFT3Cell(FaceTri *faces, SVector *points, int count,
                          s8 *codes);
  static void DrawGT3Cell(FaceTriG *faces, SVector *points, int count,
                          s8 *codes);
  static void DrawFT4Cell(FaceQuad *faces, SVector *points, int count,
                          s8 *codes);
  static void DrawGT4Cell(FaceQuadG *faces, SVector *points, int count,
                          s8 *codes);
  // chunk_54c's: an environment-mapped mesh's UVs (into count points' pads,
  // from their packed normals) from the model's matrix and the eye, and the
  // model's colour applied to the packets from prim on
  static void EnvMapUVs(Matrix *model, Vector3 *eye, SVector *points,
                        u32 *normals, int count);
  static void ApplyColour(u8 *prim, u32 colour);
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

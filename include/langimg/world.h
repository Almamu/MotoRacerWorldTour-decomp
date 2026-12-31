#ifndef LANGIMG_WORLD_H
#define LANGIMG_WORLD_H

#include "common.h"
#include "langimg/svector.h"
#include "langimg/vector.h"
#include <libgte.h>

// The level's ground ("world", SDF root 6, the race module's m_world;
// docs/formats/sdf.md, "World"): one mesh, split into blocks (points with an
// origin) and sectors (batches of its faces), in a grid of cells over x and z.
// Each frame the view's frustum collects the cells it covers into three lists.
// No class name is known (docs/decomp.md, "C++ names").

// The classes are declared outside extern "C" (their destructors' member
// calls need it: docs/decomp.md, "C++ names")
// WorldCell::m_sector: none
#define WORLD_SECTOR_NONE (-1)
#define WORLD_FACE_TWO_SIDED_SHIFT 8 // WorldFace::FLAG_TWO_SIDED's bit
// A face's size (WorldFace), and with its colour word (WorldFaceSet::m_wide)
#define WORLD_FACE_SIZE 8
#define WORLD_WIDE_FACE_SIZE 12

// A cell of the grid (12 bytes): its objects and its sector
// WorldCell::m_count's bit 15 (Frustum::ScanSpan)
#define WORLD_CELL_FLAG_VISITED 0x8000

struct WorldCell {
  short m_x, m_z;     // its place on the grid (x, z)
  Cobjet **m_objects; // the objects in it
  u16 m_count;        // how many (bit 15: visited, at run time)
  short m_sector;     // its sector, or WORLD_SECTOR_NONE
};

// A sector (16 bytes): a batch of the ground's faces, on one block
struct WorldViewSector;
struct WorldSector {
  short m_firstFace;  // its first face
  short m_block;      // its block (the track point its points follow)
  u8 m_faceCount;     // how many faces
  u8 m_pointCount;    // how many points
  short m_firstIndex; // its first point index
  WorldViewSector
      *m_views[2]; // per player's view, at run time (WorldView::m_index's)
};

// A block (12 bytes): the origin its points are relative to
struct WorldBlock {
  short m_x, m_z;
  short m_y;   // never read (the block is placed at y 0: IdTable::Ref)
  short m_idx; // 0x06
  int m_pad08; // never read
};

// The ground's mesh (docs/formats/sdf.md, "Meshes"), as the world's draw item
// holds it
struct WorldFaceSet;
struct WorldMesh {
  u8 m_pad00[4];
  short m_pointCount; // how many points
  u8 m_pad06[0x12];
  SVector *m_points; // 0x18: its points
  u8 m_pad1C[0xC];
  WorldFaceSet *m_faceSet; // 0x28: its faces and textures
};

// A face of the ground (8 bytes, 12 when the set's m_wide is 1: with its colour
// word, or its colours' address when shaded)
struct WorldFace {
  // m_flags (0x80 is copied to its piece's 0x20: its meaning isn't known)
  enum {
    FLAG_QUAD = 0xC, // both bits: four points
    FLAG_SHADED = 0x10,
    FLAG_SEMI_TRANS = 0x40,
    FLAG_TWO_SIDED = 0x100
  };

  u16 m_flags;      // FLAG_*; the depth's bias in the low two bits
  u16 m_texture;    // its texture's offset into the set's m_textures
  u32 m_points;     // its points, a byte each (indices into the sector's)
  union {           // when wide:
    u32 m_colour;   // its colour
    u32 *m_colours; // or, shaded, its colours' address
  };
};

// A face's texture: its points' UVs (the CLUT and the texture page in the first
// two words' top halves), then its colour, or its four colours when shaded
struct WorldFaceTex {
  u32 m_uv0; // the first point's UV, the CLUT above
  u32 m_uv1; // the second's, the texture page above
  union {
    u32 m_uv23;     // the third's and the fourth's
    u16 m_uv23s[2]; // the same, each
  };
  u32 m_colors[4];
};

// The mesh's faces and their textures
struct WorldFaceSet {
  u8 m_pad00[0x16];
  u8 m_wide;      // 1: each face has a colour word at 8 (12 bytes, not 8)
  u8 *m_faces;    // 0x18: the faces (WorldFace, 8 or 12 bytes each)
  u8 *m_textures; // 0x1C: the textures (WorldFaceTex), by the faces' offsets
};

// A row of the grid (World::m_rows'): its runs of cells (filled when
// positive, empty when negative), how many, and its first cell's index
struct WorldRow {
  u8 m_pad00; // no use as a field (only its place in the struct)
  u8 m_n;
  u8 m_pad02[4];
  u16 m_base;
  s8 *m_runs;
};

struct World {
  u8 m_pad00[4];
  WorldRow **m_rows; // 0x04: the grid's rows, by z (0: no cells in it)
  int m_width;       // its width, in cells
  u8 m_pad0C[4];
  int m_height; // 0x10: its height
  int m_cellCount;
  int m_countC; // 0x18: how many cells are in each visible list (at run time)
  int m_countB;
  int m_countA;
  WorldCell *m_cells;
  WorldCell **m_visC; // 0x28: the visible lists (allocated by chunk_37)
  WorldCell **m_visB;
  WorldCell **m_visA;
  int m_cellDiagonal; // a cell's diagonal, in 32nds
  int m_viewDistance; // how far objects are seen (10 times m_cellDiagonal)
  u8 m_pad3C[4];
  int m_indexCount;  // how many point indices
  int m_blockCount;  // how many blocks
  int m_sectorCount; // how many sectors
  u8 m_pad4C[4];
  WorldSector *m_sectors; // 0x50
  WorldBlock *m_blocks;
  short *m_indices; // 0x58: the sectors' point indices
  u8 m_pad5C[4];    // the ground's draw item, from here (0x2C bytes)
  WorldMesh *m_mesh;

  // The world's renderer (render_world.cpp; render.h): the state set up in
  // the scratchpad and the world drawn, its objects drawn, and block i's
  // origin moved into the camera's frame (the GTE's translation), returning
  // its first point in the mesh's points
  static void Draw();
  static void DrawObjects();
  static SVector *SetAnchor(int block, SVector *points);
};

// Each player's view of the ground (chunks 60b-61, 0x74 bytes; the two of them
// at 0x800CAFB8 and 0x800CB02C): the sectors it saw lately, each with its faces
// made into packets once per frame's parity, and the blocks they're on, placed
// from the camera. Its pools hand out fixed-size items.

// A PiecePool's most items (its m_n is a short)
#define WORLD_VIEW_POOL_MAX_ITEMS 0x7FFF
// A face's node's size (WorldPiece): a flat one's packet a textured quad's 10
// words (POLY_FT4), a shaded one's all of m_packet (POLY_GT4)
#define WORLD_VIEW_FLAT_NODE_SIZE 0x38
#define WORLD_VIEW_SHADED_NODE_SIZE 0x44
// The frames' parities (m_frame & 1), each with its own nodes: an entry not
// seen for this many frames has none left (WorldViewSector)
#define WORLD_VIEW_PARITIES 2
// WorldView::m_load: all of a pool or of the frame's lines (Frustum::SetView:
// 0x100 is the far distance as it is)
#define WORLD_VIEW_LOAD_ALL 281

// A pool of the sectors' entries (0x68 bytes each, WorldViewSector)
struct NodePool {
  WorldViewSector *m_used;  // the entries in use (the newest; they're linked
                            // both ways)
  WorldViewSector *m_items; // 0x04
  WorldViewSector **m_free; // 0x08
  short m_freeCount;        // how many free
  short m_count;            // how many

  void Alloc(int count);
  NodePool();  // zeroed
  ~NodePool(); // Free
  void Free();
  void Reset();
  // An item taken from the pool and put at the head of its list, or 0
  // (worldview.cpp's inline)
  inline WorldViewSector *Take();
};

// A pool of items of any size (0x10 bytes): the faces' nodes, given back by
// PiecePool::NodeListAddChain
struct PiecePool {
  short m_size;
  short m_nfree;
  short m_n;
  u8 **m_free;
  u8 *m_items; // 0x0C

  void Alloc(int count, int size);
  PiecePool();  // zeroed
  ~PiecePool(); // Free
  void Free();
  void Reset();
  // A chain of pieces added (worldview.cpp's own)
  void NodeListAddChain(struct WorldPiece *piece);
  // A free piece taken, or 0 (worldview.cpp's inline)
  inline struct WorldPiece *Take();
};

// A block placed (36 bytes): its points, its origin, and where it is from the
// camera
struct WorldViewBlock {
  WorldViewBlock *m_next;
  WorldViewBlock
      *m_prev; // the older (WorldView::PlacePoints walks them from the newest)
  SVector *m_points; // 0x08: the mesh's points from the block's
  Vector3 m_pos;     // 0x0C: its origin (x, 0, z, 20.12)
  Vector3 m_view;    // 0x18: from the camera, turned (the strips' translation)
  WorldViewBlock() {}
};

// A block's references and its item
struct IdRef {
  short m_n;
  short m_item;
};

// The blocks in use (0x20 bytes): one item each, made with its first reference
struct IdTable {
  SVector *m_points;       // the mesh's points
  WorldBlock *m_blocks;    // 0x04
  IdRef *m_refs;           // 0x08: per block
  WorldViewBlock *m_items; // 0x0C
  WorldViewBlock *m_last;  // 0x10: the newest
  short *m_free;           // 0x14: the free items
  short m_n;               // 0x18: how many items
  short m_nfree;
  short m_blockCount; // 0x1C

  void Alloc(int itemCount, int blockCount, WorldBlock *blocks,
             SVector *points);
  IdTable();  // zeroed
  ~IdTable(); // Free
  void Free();
  void Reset();
  WorldViewBlock *Ref(int block);
  void Release(int block);
};

#define WORLD_PIECE_FLAG_TWO_SIDED 0x10 // m_flags: drawn from behind too

// A face's node of a PiecePool (chunk_60b's WorldView::MakePackets makes them,
// chained by m_next; PiecePool::NodeListAddChain gives a chain back): its
// texture, flags and depth, and its packet
struct WorldPiece {
  struct WorldFaceTex *m_tex;
  WorldPiece *m_next;
  // its kind (WorldView::MakePackets): flat or shaded, three or four points
  enum {
    KIND_QUAD = 1,
    KIND_SHADED = 2,
    KIND_FT3 = 0,
    KIND_FT4 = KIND_QUAD,
    KIND_GT3 = KIND_SHADED,
    KIND_GT4 = KIND_SHADED | KIND_QUAD
  };

  int m_flags;      // 0x08: WORLD_PIECE_FLAG_TWO_SIDED and 0x20 from the face's
                    // flags
  u32 m_depth;      // 0x0C
  u32 m_packet[13]; // 0x10
};

// A sector as a view has it (0x68 bytes, its NodePool's; the sector's
// WorldSector::m_views entry for the view points at it): its block placed, its
// faces' nodes by kind and the frame's parity, the frame it was last seen in,
// and its points' indices and faces
struct WorldViewSector {
  WorldViewSector *m_prev; // the newer
  WorldViewSector *m_next; // 0x04: the older
  WorldViewBlock *m_block; // 0x08
  WorldPiece
      *m_ft3[2]; // 0x0C: per parity: the nodes given back to the view's m_flat
  WorldPiece *m_ft4[2];
  WorldPiece *m_gt3[2]; // 0x1C: and to its m_shaded
  WorldPiece *m_gt4[2];
  u16 m_frame;      // 0x2C: when it was last seen
  s8 m_done[2];     // 0x2E: its nodes made, per parity
  short *m_indices; // 0x30: its points' indices (the mesh's)
  s8 m_pointCount;  // 0x34
  s8 m_faceCount;   // 0x35
  u8 m_unused36;    // never read
  u8 m_failed;      // 0x37: bits 0 and 1: its nodes not all made, per parity
  u8 *m_faces;      // 0x38: its faces (12 or 8 bytes each, by the model)
  WorldViewSector **m_owner; // 0x3C: the sector's entry pointing at it
  short m_id;                // 0x40: its block's
  u8 m_pad42[0x26];
};

struct WorldView {
  int m_index; // which of the sectors' two entries is its own (WorldSector's
               // m_views)
  WorldMesh *m_mesh;  // 0x04: the ground's
  u16 m_frame;        // 0x08
  IdTable m_blocks;   // 0x0C
  NodePool m_sectors; // 0x2C
  PiecePool m_flat;   // 0x3C: the flat faces' nodes (0x38 bytes)
  PiecePool m_shaded; // 0x4C: the shaded faces' (0x44 bytes)
  // From 0x5C, cleared each frame: the load (WorldView::Draw), then half the
  // flat and the shaded nodes in use
  u16 m_load; // the most of the pools' shares in use (WORLD_VIEW_LOAD_ALL: all)
              // and the frame's times' (Frustum::SetView shortens the view by
              // it)
  u16 m_flatHalf;
  u16 m_shadedHalf;
  short m_unused62[5]; // cleared each frame, never read
  u16 m_flatMost;      // 0x6C: the most nodes in use, of each pool
  u16 m_shadedMost;
  u16 m_sectorsMost; // 0x70

  // Its pools and table made, for the mesh and its blocks; spareCount unread
  void Setup(int blockCount, int sectorCount, int flatCount, int shadedCount,
             int spareCount, WorldMesh *mesh, WorldBlock *blocks, int index);
  WorldView();  // its pools' and table's constructors, then zeroed
  ~WorldView(); // Free, then its members' destructors
  void Free();
  void BeginFrame();
  void Draw();
  void ReleaseOld();
  void BuildPending();
  void PlacePoints();
  void DrawSectors();
  // A sector's faces made into packets (worldview.cpp's own)
  void MakePackets(struct WorldViewSector *entry, struct WorldFace *face,
                   int count);
  // A cell's sector added, its entry made the first time (visList, the visible
  // list it is from, 0 or 1, unread); its frame set
  void AddSector(WorldCell *cell, int visList);
  // A strip's faces drawn, first the first (hand-written: worldview_draw.s)
  void DrawGT3(WorldPiece *first);
  void DrawGT4(WorldPiece *first);
  void DrawFT3(WorldPiece *first);
  void DrawFT4(WorldPiece *first);

  // A strip's count points (indices into points) projected into the
  // scratchpad (worldview.cpp)
  static void Project(SVector *points, short *indices, int count);
};

// The players' views (modulemr3.cpp's)
extern WorldView gWorldViews[2];

// The hand-written drawers of a strip's list of faces' nodes
// (src/langimg/worldview_draw.s)

#endif

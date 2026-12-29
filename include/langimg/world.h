#ifndef LANGIMG_WORLD_H
#define LANGIMG_WORLD_H

#include "common.h"
#include "langimg/vector.h"
#include "psyq.h"

// The level's ground ("world", SDF root 6, the race module's m_world;
// docs/formats/sdf.md, "World"): one mesh, split into blocks (points with an
// origin) and sectors (batches of its faces), in a grid of cells over x and z.
// Each frame the view's frustum collects the cells it covers into three lists.
// No class name is known (docs/decomp.md, "C++ names").

extern "C" {
// The second player's view (modulemr3.cpp's second name in gWorldViews)
extern int gWorldView1;

// A cell of the grid (12 bytes): its objects and its sector
struct WorldCell {
  short m_x, m_z;   // its place on the grid (x, z)
  void **m_objects; // the Cobjets in it
  u16 m_count;      // how many (bit 15: visited, at run time)
  short m_sector;   // its sector, or -1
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
  short m_04;  // never read (the block is placed at y 0: IdTableRef)
  short m_idx; // 0x06
  int m_08;    // never read
};

// The ground's mesh (docs/formats/sdf.md, "Meshes"), as the world's draw item
// holds it
struct WorldFaceSet;
struct WorldMesh {
  u8 m_00[4];
  short m_pointCount; // how many points
  u8 m_06[0x12];
  SVECTOR *m_points; // 0x18: its points
  u8 m_1C[0xC];
  WorldFaceSet *m_faceSet; // 0x28: its faces and textures
};

// A face of the ground (8 bytes, 12 when the set's m_wide is 1: with its colour
// word, or its colours' address when shaded)
struct WorldFace {
  u16 m_flags;   // 0xC four points, 0x10 shaded, 0x40 semi-transparent, 0x100
                 // two-sided; the depth's bias in the low two bits
  u16 m_texture; // its texture's offset into the set's m_textures
  u32 m_points;  // its points, a byte each (indices into the sector's)
  u32 m_colour;  // its colour (or its colours' address), when wide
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
  u8 m_00[0x16];
  u8 m_wide;      // 1: each face has a colour word at 8 (12 bytes, not 8)
  u8 m_17;        // no use as a field (only its place in the struct)
  u8 *m_faces;    // 0x18: the faces (WorldFace, 8 or 12 bytes each)
  u8 *m_textures; // 0x1C: the textures (WorldFaceTex), by the faces' offsets
};

// A row of the grid (World::m_rows'): its runs of cells (filled when
// positive, empty when negative), how many, and its first cell's index
struct WorldRow {
  u8 m_00; // no use as a field (only its place in the struct)
  u8 m_n;
  u8 m_02[4];
  u16 m_base;
  s8 *m_runs;
};

struct World {
  u8 m_00[4];
  WorldRow **m_rows; // 0x04: the grid's rows, by z (0: no cells in it)
  int m_width;       // its width, in cells
  u8 m_0C[4];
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
  int m_viewDistance; // how far objects are seen (10 times m_34)
  u8 m_3C[4];
  int m_indexCount;  // how many point indices
  int m_blockCount;  // how many blocks
  int m_sectorCount; // how many sectors
  u8 m_4C[4];
  WorldSector *m_sectors; // 0x50
  WorldBlock *m_blocks;
  short *m_indices; // 0x58: the sectors' point indices
  u8 m_5C[4];       // the ground's draw item, from here (0x2C bytes)
  WorldMesh *m_mesh;
};

// Each player's view of the ground (chunks 60b-61, 0x74 bytes; the two of them
// at 0x800CAFB8 and 0x800CB02C): the sectors it saw lately, each with its faces
// made into packets once per frame's parity, and the blocks they're on, placed
// from the camera. Its pools hand out fixed-size items.

// A pool of the sectors' entries (0x68 bytes each, WorldViewSector)
struct NodePool {
  int m_used;  // the entries in use (the newest; they're linked both ways)
  u8 *m_items; // 0x04
  u8 **m_free; // 0x08
  short m_freeCount; // how many free
  short m_count;     // how many
};

// A pool of items of any size (0x10 bytes): the faces' nodes, given back by
// NodeListAddChain
struct PiecePool {
  short m_size;
  short m_nfree;
  short m_n;
  u8 m_06[2];
  u8 **m_free;
  u8 *m_items; // 0x0C
};

// A block placed (36 bytes): its points, its origin, and where it is from the
// camera
struct WorldViewBlock {
  WorldViewBlock *m_next;
  WorldViewBlock
      *m_prev;    // the older (WorldViewPlacePoints walks them from the newest)
  u8 *m_points;   // 0x08: the mesh's points from the block's (8 bytes each)
  Vector3 m_pos;  // 0x0C: its origin (x, 0, z, 20.12)
  Vector3 m_view; // 0x18: from the camera, turned (the strips' translation)
  WorldViewBlock() {}
};

// A block's references and its item
struct IdRef {
  short m_n;
  short m_item;
};

// The blocks in use (0x20 bytes): one item each, made with its first reference
struct IdTable {
  u8 *m_points;            // the mesh's points (8 bytes each)
  WorldBlock *m_blocks;    // 0x04
  IdRef *m_refs;           // 0x08: per block
  WorldViewBlock *m_items; // 0x0C
  WorldViewBlock *m_last;  // 0x10: the newest
  short *m_free;           // 0x14: the free items
  short m_n;               // 0x18: how many items
  short m_nfree;
  short m_blockCount; // 0x1C
};

// A face's node of a PiecePool (chunk_60b's WorldViewMakePackets makes them,
// chained by m_next; NodeListAddChain gives a chain back): its texture, flags
// and depth, and its packet
struct WorldPiece {
  struct WorldFaceTex *m_tex;
  WorldPiece *m_next;
  int m_flags;      // 0x08: 0x10 and 0x20 from the face's 0x100 and 0x80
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
  u8 m_36;          // never read
  u8 m_failed;      // 0x37: bits 0 and 1: its nodes not all made, per parity
  u8 *m_faces;      // 0x38: its faces (12 or 8 bytes each, by the model)
  WorldViewSector **m_owner; // 0x3C: the sector's entry pointing at it
  short m_id;                // 0x40: its block's
  u8 m_42[0x26];
};

struct WorldView {
  int m_index; // which of the sectors' two entries is its own (WorldSector's
               // m_views)
  WorldMesh *m_mesh; // 0x04: the ground's
  u16 m_frame;       // 0x08
  u8 m_0A[2];
  IdTable m_blocks;   // 0x0C
  NodePool m_sectors; // 0x2C
  PiecePool m_flat;   // 0x3C: the flat faces' nodes (0x38 bytes)
  PiecePool m_shaded; // 0x4C: the shaded faces' (0x44 bytes)
  // From 0x5C, cleared each frame: the load (WorldViewDraw), then half the flat
  // and the shaded nodes in use
  short
      m_load; // the most of the pools' shares in use (281: all) and the frame's
              // times' (chunk_03's Frustum::SetView shortens the view by it)
  u16 m_flatHalf;
  u16 m_shadedHalf;
  short m_62[5];  // cleared each frame, never read
  u16 m_flatMost; // 0x6C: the most nodes in use, of each pool
  u16 m_shadedMost;
  u16 m_sectorsMost; // 0x70
  u8 m_72[2];
};

// The pools made (zeroed), deleted (flags & 1: freed too), given n items (of
// size bytes, at most 0x7FFF; the node pool's of 0x68), freed, and every item
// free again
PiecePool *PiecePoolInit(PiecePool *p);
void PiecePoolDelete(PiecePool *p, int flags);
void PiecePoolAlloc(PiecePool *o, int n, int size);
void PiecePoolFree(PiecePool *p);
void PiecePoolReset(PiecePool *o);
NodePool *NodePoolInit(NodePool *p);
void NodePoolDelete(NodePool *p, int flags);
void NodePoolAlloc(NodePool *p, int n);
void NodePoolFree(NodePool *q);
void NodePoolReset(NodePool *p);
// The blocks' table the same way: n items for m blocks (WorldBlock *a, the
// points at x); a block's item referenced (made with its first reference; 0 if
// none is free) and released
IdTable *IdTableInit(IdTable *p);
void IdTableDelete(IdTable *p, int flags);
void IdTableAlloc(IdTable *o, int n, int m, int a, int x);
void IdTableFree(IdTable *p);
void IdTableReset(IdTable *o);
WorldViewBlock *IdTableRef(IdTable *o, int i);
void IdTableRelease(IdTable *o, int i);

// A view made and deleted, set up (for player l, the ground's mesh g and its k
// blocks; the pools' sizes a to f) and freed; each frame begun, then drawn: the
// entries past their frame released, the pending ones made into packets, the
// blocks placed and the sectors drawn (chunk_61)
WorldView *WorldViewInit(WorldView *h);
void WorldViewDelete(WorldView *h, int flags);
void WorldViewSetup(WorldView *h, int a, int b, int c, int e, int f,
                    WorldMesh *g, int k, int l);
void WorldViewFree(WorldView *h);
void WorldViewBeginFrame(WorldView *c);
void WorldViewDraw(WorldView *o);
void WorldViewReleaseOld(WorldView *o);
void WorldViewBuildPending(WorldView *o);
void WorldViewPlacePoints(WorldView *o);
void WorldViewDrawSectors(WorldView *v);
// A strip's n points (indices idx into pts) projected into the scratchpad
void WorldViewProject(int *pts, short *idx, int n);
// A cell's sector added, its entry made the first time (f, 0 or 1, unread); its
// frame set
void WorldViewAddSector(WorldView *h, WorldCell *w, int f);
// The hand-written drawers of a strip's list of faces' nodes
// (src/langimg/worldview_draw.s)
void WorldViewDrawGT3(WorldView *v, WorldPiece *p);
void WorldViewDrawGT4(WorldView *v, WorldPiece *p);
void WorldViewDrawFT3(WorldView *v, WorldPiece *p);
void WorldViewDrawFT4(WorldView *v, WorldPiece *p);
// chunk_61b's: the views' file's static initializer
void WorldViewStaticInit(void);
}

#endif

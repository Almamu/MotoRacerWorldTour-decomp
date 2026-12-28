#ifndef LANGIMG_WORLD_H
#define LANGIMG_WORLD_H

#include "common.h"
#include "langimg/vector.h"

// The level's ground ("world", SDF root 6, the race module's m_world; docs/formats/sdf.md,
// "World"): one mesh, split into blocks (points with an origin) and sectors (batches of its
// faces), in a grid of cells over x and z. Each frame the view's frustum collects the cells it
// covers into three lists. No class name is known (docs/decomp.md, "C++ names").

extern "C" {

// A cell of the grid (12 bytes): its objects and its sector
struct WorldCell {
    short m_x, m_z;   // its place on the grid (x, z)
    void **m_objects; // the Cobjets in it
    u16 m_count;      // how many (bit 15: visited, at run time)
    short m_sector;   // its sector, or -1
};

// A sector (16 bytes): a batch of the ground's faces, on one block
struct WorldSector {
    short m_firstFace;  // its first face
    short m_block;      // its block (the track point its points follow)
    u8 m_faceCount;     // how many faces
    u8 m_05;            // how many points
    short m_firstIndex; // its first point index
    void *m_08[2];      // per player's view, at run time (chunk_60b's)
};

// A block (12 bytes): the origin its points are relative to
struct WorldBlock {
    short m_x, m_z;
    short m_04;
    short m_idx; // 0x06
    int m_08;
};

// The ground's mesh (docs/formats/sdf.md, "Meshes"), as the world's draw item holds it
struct WorldMesh {
    u8 m_00[4];
    short m_04; // how many points
    u8 m_06[0x12];
    void *m_points; // 0x18: its points (chunk_65's Pt65)
    u8 m_1C[0xC];
    void *m_28; // its faces and textures (chunk_65's Set65)
};

// A row of the grid (World::m_rows'): its runs of cells (filled when
// positive, empty when negative), how many, and its first cell's index
struct WorldRow {
    u8 m_00;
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
    int m_34; // a cell's diagonal, in 32nds
    int m_38; // how far objects are seen (10 times m_34)
    u8 m_3C[4];
    int m_40; // how many point indices
    int m_44; // how many blocks
    int m_48; // how many sectors
    u8 m_4C[4];
    WorldSector *m_sectors; // 0x50
    WorldBlock *m_blocks;
    short *m_indices; // 0x58: the sectors' point indices
    u8 m_5C[4];       // the ground's draw item, from here (0x2C bytes)
    WorldMesh *m_mesh;
};

// Each player's view of the ground (chunks 60b-61, 0x74 bytes; the two of them at 0x800CAFB8 and
// 0x800CB02C): the sectors it saw lately, each with its faces made into packets once per frame's
// parity, and the blocks they're on, placed from the camera. Its pools hand out fixed-size items.

// A pool of the sectors' entries (0x68 bytes each, chunk_60b's Ent60 and Node68)
struct NodePool {
    int m_00;    // the entries in use (the newest; they're linked both ways)
    u8 *m_items; // 0x04
    u8 **m_free; // 0x08
    short m_0C;  // how many free
    short m_0E;  // how many
};

// A pool of items of any size (0x10 bytes): the faces' nodes, given back by NodeListAddChain
struct PiecePool {
    short m_size;
    short m_nfree;
    short m_n;
    u8 m_06[2];
    u8 **m_free;
    u8 *m_items; // 0x0C
};

// A block placed (36 bytes): its points, its origin, and where it is from the camera
struct WorldViewBlock {
    WorldViewBlock *m_next;
    WorldViewBlock *m_prev; // the older (WorldViewPlacePoints walks them from the newest)
    u8 *m_points;           // 0x08: the mesh's points from the block's (8 bytes each)
    Vector3 m_pos;          // 0x0C: its origin (x, 0, z, 20.12)
    Vector3 m_view;         // 0x18: from the camera, turned (the strips' translation)
    WorldViewBlock() {
    }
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

struct WorldView {
    int m_index;       // which of the sectors' two entries is its own (WorldSector's m_08)
    WorldMesh *m_mesh; // 0x04: the ground's
    u16 m_frame;       // 0x08
    u8 m_0A[2];
    IdTable m_blocks;   // 0x0C
    NodePool m_sectors; // 0x2C
    PiecePool m_flat;   // 0x3C: the flat faces' nodes (0x38 bytes)
    PiecePool m_shaded; // 0x4C: the shaded faces' (0x44 bytes)
    // From 0x5C, cleared each frame: the load (WorldViewDraw), then half the flat and the
    // shaded nodes in use
    short
        m_load; // the most of the pools' shares in use (281: all) and the frame's times' (chunk_03's
                // FrustumSetView shortens the view by it)
    u16 m_flatHalf;
    u16 m_shadedHalf;
    short m_62[5];
    u16 m_flatMost; // 0x6C: the most nodes in use, of each pool
    u16 m_shadedMost;
    u16 m_sectorsMost; // 0x70
    u8 m_72[2];
};

// The pools made (zeroed), deleted (flags & 1: freed too), given n items (of size bytes, at most
// 0x7FFF; the node pool's of 0x68), freed, and every item free again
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
// The blocks' table the same way: n items for m blocks (WorldBlock *a, the points at x); a
// block's item referenced (made with its first reference; 0 if none is free) and released
IdTable *IdTableInit(IdTable *p);
void IdTableDelete(IdTable *p, int flags);
void IdTableAlloc(IdTable *o, int n, int m, int a, int x);
void IdTableFree(IdTable *p);
void IdTableReset(IdTable *o);
WorldViewBlock *IdTableRef(IdTable *o, int i);
void IdTableRelease(IdTable *o, int i);

// A view made and deleted, set up (for player l, the ground's mesh g and its k blocks; the pools'
// sizes a to f) and freed; each frame begun, then drawn: the entries past their frame released,
// the pending ones made into packets, the blocks placed and the sectors drawn (chunk_61)
WorldView *WorldViewInit(WorldView *h);
void WorldViewDelete(WorldView *h, int flags);
void WorldViewSetup(WorldView *h, int a, int b, int c, int e, int f, WorldMesh *g, int k, int l);
void WorldViewFree(WorldView *h);
void WorldViewBeginFrame(WorldView *c);
void WorldViewDraw(WorldView *o);
void WorldViewReleaseOld(WorldView *o);
void WorldViewBuildPending(WorldView *o);
void WorldViewPlacePoints(WorldView *o);
void WorldViewDrawSectors(WorldView *v);
// A strip's n points (indices idx into pts) projected into the scratchpad
void WorldViewProject(int *pts, short *idx, int n);
// A cell's sector added, its entry made the first time (f, 0 or 1, unread); its frame set
void WorldViewAddSector(WorldView *h, WorldCell *w, int f);
// chunk_61's hand-written drawers of a strip's list of faces' nodes
void WorldViewDrawGT3(WorldView *v, void *p);
void WorldViewDrawGT4(WorldView *v, void *p);
void WorldViewDrawFT3(WorldView *v, void *p);
void WorldViewDrawFT4(WorldView *v, void *p);
// chunk_61b's: the views' file's static initializer
void WorldViewStaticInit(void);
}

#endif

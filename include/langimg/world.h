#ifndef LANGIMG_WORLD_H
#define LANGIMG_WORLD_H

#include "common.h"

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
}

#endif

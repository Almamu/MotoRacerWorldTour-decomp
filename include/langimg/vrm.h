#ifndef LANGIMG_VRM_H
#define LANGIMG_VRM_H

// chunk_65's texture bank, the .Vrm loaded (docs/formats/vrm.md): its image
// sent to VRAM and freed, its chunks (textures, palettes, fonts) kept and
// found by their names' hashes. The objects, widgets and sprites that name
// a chunk by its hash have it replaced by the chunk's address once the bank
// is loaded (chunks 02, 03, 20, 72). Plain names: no class is known.

#include "common.h"

// A chunk's entry (12 bytes)
struct VrmChunk {
  int m_offset; // in the descriptors (gVrmData)
  int m_tag;    // 'BLKS', 'DPAL', 'FNTS' or 'LPAL', as a word
  int m_hash;   // its name's hash
};

// Draw's align: its bits across and down (VrmTexture::ALIGN_*)
#define VRM_TEXTURE_ALIGN_ACROSS 0xF0
#define VRM_TEXTURE_ALIGN_DOWN 0xF00

// A texture, a BLKS chunk's descriptor (docs/formats/vrm.md; Vrm::s_table's
// entries): laid out as a POLY_FT4's texture fields, the corners' u and v, the
// CLUT and the page (more follows: its palettes). A model's faces keep the same
// 12 bytes (mesh.h's, at their 0xC)
struct VrmTexture {
  u8 m_u0, m_v0;
  u16 m_clut;
  u8 m_u1, m_v1;
  u16 m_tpage;
  u8 m_u2, m_v2;
  u8 m_u3, m_v3;

  // Draw's and DrawScaled's align: where (x, y) is on the sprite, across
  // (VRM_TEXTURE_ALIGN_ACROSS's bits) and down (VRM_TEXTURE_ALIGN_DOWN's); 0 is
  // its top left
  enum {
    ALIGN_CENTRE = 0x10,  // centred on x
    ALIGN_RIGHT = 0x20,   // left of x
    ALIGN_MIDDLE = 0x100, // centred on y
    ALIGN_BOTTOM = 0x200  // above y
  };

  // Drawn at (x, y) as a sprite (sprite.h; chunk_51's), at its size, or
  // scaled by scaleX and scaleY (4.12; by their inverse when scaled), placed by
  // align (ALIGN_*). Each returns 1
  int Draw(int align, int x, int y);
  int DrawScaled(int align, int x, int y, int scaleX, int scaleY, int scaled);
};

#define VRM_TAG_BLKS 0x534B4C42 // a texture
#define VRM_TAG_LPAL 0x4C41504C // relocated by Vrm::Load (no bank has one)

extern void *gVrm; // the bank loaded, cut to its descriptors
// Five words before them in chunk_65's .sbss that nothing reads
// (docs/data_map.md, ".bss"). Declared here, before the bank's: GCC writes an
// uninitialized global where its name is first declared, so in render.cpp
// alone they would follow gVrmChunkCount (and an array of five goes on 8)
extern int gUnreadVrmWord0, gUnreadVrmWord1, gUnreadVrmWord2, gUnreadVrmWord3,
    gUnreadVrmWord4;
extern VrmChunk *gVrmChunks; // its chunks' entries
extern char *gVrmData;       // its descriptors
extern int gVrmChunkCount;   // the entries
extern int gUnreadVrmWord5;  // after them in chunk_65's .sbss; nothing reads it

#define VRM_TABLE_SIZE 292   // s_table's entries
#define VRM_TABLE_HASHES 163 // the ones FillTable fills (s_tableHashes')

// The texture bank (gVrm, its chunks and descriptors; render_world.cpp)
struct Vrm {
  static VrmChunk *FindChunk(int hash); // the chunk with this hash, or 0
  // A bank loaded (Archive::LoadFile), its image sent to VRAM
  static int Load(const char *name);
  static int Free(); // the bank freed

  // loading.cpp's: the chunks the game uses, by index (docs/formats/vrm.md):
  // each one's descriptor in the bank (gVrmData: a texture's BLKS words, a
  // font's FNTS header, a palette's DPAL), found by the hashes of the level's
  // list, s_tableHashes (SDF root 14), or 0 where the bank has none. FillTable
  // fills the first 163 of 292; the fonts are 16-20. Its users read an entry
  // as the type it is, so it's declared untyped.
  static void *s_table[];
  static int
      *s_tableHashes; // the hashes of s_table's chunks (VRM_TABLE_HASHES)
  // The chunks found by their hashes (s_tableHashes) into s_table, 0 for those
  // not in the bank
  static void FillTable(void);
};

#endif

#ifndef LANGIMG_VRM_H
#define LANGIMG_VRM_H

// chunk_65's texture bank, the .Vrm loaded (docs/formats/vrm.md): its image
// sent to VRAM and freed, its chunks (textures, palettes, fonts) kept and
// found by their names' hashes. The objects, widgets and sprites that name
// a chunk by its hash have it replaced by the chunk's address once the bank
// is loaded (chunks 02, 03, 20, 72). Plain names: no class is known.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

// A chunk's entry (12 bytes)
struct VrmChunk {
    int m_offset; // in the descriptors (gVrmData)
    int m_tag;    // 'BLKS', 'DPAL', 'FNTS' or 'LPAL', as a word
    int m_hash;   // its name's hash
};

#define VRM_TAG_BLKS 0x534B4C42 // a texture
#define VRM_TAG_LPAL 0x4C41504C // relocated by VrmLoad (no bank has one)

extern void *gVrm; // the bank loaded, cut to its descriptors
// Five words before them in chunk_65's .sbss that nothing reads (docs/data_map.md, ".bss")
extern int D_800CBE6C, D_800CBE70, D_800CBE74, D_800CBE78, D_800CBE7C;
extern VrmChunk *gVrmChunks; // its chunks' entries
extern char *gVrmData;       // its descriptors
extern int gVrmChunkCount;   // the entries
extern int D_800CBE8C;       // after them in chunk_65's .sbss; nothing reads it

VrmChunk *VrmFindChunk(int hash); // the chunk with this hash, or 0
int VrmLoad(char *name);          // a bank loaded (LoadFile), its image sent to VRAM
int VrmFree(void);                // the bank freed

#ifdef __cplusplus
}
#endif

#endif
